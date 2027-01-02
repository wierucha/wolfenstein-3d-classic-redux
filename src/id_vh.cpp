#include "wl_def.h"
#include "padglyph.h"
#include "pc98.h"
#include "burger.h"


pictabletype	*pictable;
SDL_Surface     *latchpics[NUMLATCHPICS];

int	    px,py;
byte	fontcolor,backcolor;
int	    fontnumber;

//==========================================================================

int footerstate = -1;		// -1 = no bottom line on the screen, 0 = keys, 1 = pad
int footeractions;			// more actions than move, select and back, 0 = none

// The font of the current texts. SMALLFONT is the one of the texts that the original does not have.
fontstruct *VW_Font (void)
{
	if (pc98fonts[fontnumber])
		return pc98fonts[fontnumber];
	return (fontstruct *) grsegs[STARTFONT + (fontnumber == SMALLFONT ? 0 : fontnumber)];
}

void VWB_DrawPropString(const char* string)
{
	fontstruct  *font;
	int		    width, step, height;
	byte	    *source, *dest;
	byte	    ch;
	int i;
	unsigned sx, sy;

	byte *vbuf = VL_LockSurface(curSurface);
	if(vbuf == NULL) return;

	font = VW_Font();
	height = font->height;
	// The corner of the view can be left of the first column and above the first line
	dest = vbuf + ((int) scaleFactor * (short) py + (int) screenYofs) * (ptrdiff_t) curPitch + (int) scaleFactor * px + (int) screenXofs;

	while ((ch = (byte)*string++)!=0)
	{
		if (IsPadGlyph(ch))
		{
			const bool big = height > 10;
			const int top = (height - PadGlyphSize(big)) / 2;
			const int glyphwidth = PadGlyphWidth(ch, big);
			SDL_Color color;

			for (int gy = 0; gy < PadGlyphSize(big); gy++)
				for (int gx = 0; gx < glyphwidth; gx++)
					if (PadGlyphPixel(ch, big, gx, gy, &color))
						for(sy=0; sy<scaleFactor; sy++)
							memset(dest + (scaleFactor*(gy+top)+sy)*curPitch + scaleFactor*gx,
							       PadGlyphIndex(color), scaleFactor);
			px += glyphwidth;
			dest += scaleFactor * glyphwidth;
			continue;
		}

		if (ch == LABELMARK && *string)
		{
			const byte label = (byte)*string++;

			width = Pc98_LabelWidth(label);
			for (int gy = 0; gy < height; gy++)
				for (int gx = 0; gx < width; gx++)
					if (Pc98_LabelPixel(label, gx, gy))
						for(sy=0; sy<scaleFactor; sy++)
							memset(dest + (scaleFactor*gy+sy)*curPitch + scaleFactor*gx, fontcolor, scaleFactor);
			px += width;
			dest += scaleFactor * width;
			continue;
		}

		width = step = font->width[ch];
		source = ((byte *)font)+font->location[ch];
		while (width--)
		{
			for(i=0; i<height; i++)
			{
				if(source[i*step])
				{
					for(sy=0; sy<scaleFactor; sy++)
						for(sx=0; sx<scaleFactor; sx++)
							dest[(scaleFactor*i+sy)*curPitch+sx]=fontcolor;
				}
			}

			source++;
			px++;
			dest+=scaleFactor;
		}
	}

	VL_UnlockSurface(curSurface);
}

/*
=================
=
= VL_MungePic
=
=================
*/

void VL_MungePic (byte *source, unsigned width, unsigned height)
{
	unsigned x,y,plane,size,pwidth;
	byte *temp, *dest, *srcline;

	size = width*height;

	if (width&3)
		Quit ("VL_MungePic: Not divisable by 4!");

//
// copy the pic to a temp buffer
//
	temp=(byte *) malloc(size);
    CHECKMALLOCRESULT(temp);
	memcpy (temp,source,size);

//
// munge it back into the original buffer
//
	dest = source;
	pwidth = width/4;

	for (plane=0;plane<4;plane++)
	{
		srcline = temp;
		for (y=0;y<height;y++)
		{
			for (x=0;x<pwidth;x++)
				*dest++ = *(srcline+x*4+plane);
			srcline+=width;
		}
	}

	free(temp);
}

void VWL_MeasureString (const char *string, word *width, word *height, fontstruct *font)
{
	*height = font->height;
	for (*width = 0;*string;string++)
	{
		if (IsPadGlyph(*string))
			*width += PadGlyphWidth((byte)*string, font->height > 10);
		else if (*string == LABELMARK && string[1])
			*width += Pc98_LabelWidth((byte)*++string);
		else
			*width += font->width[*((byte *)string)];	// proportional width
	}
}

void VW_MeasurePropString (const char *string, word *width, word *height)
{
	VWL_MeasureString(string,width,height,VW_Font());
}

/*
=============================================================================

				Double buffer management routines

=============================================================================
*/

void VH_UpdateScreen()
{
	VL_FlipBuffer();
}


void VWB_DrawTile8 (int x, int y, int tile)
{
	LatchDrawChar(x,y,tile);
}

void VWB_DrawTile8M (int x, int y, int tile)
{
	VL_MemToScreen (((byte *)grsegs[STARTTILE8M])+tile*64,8,8,x,y);
}

// Draws a word in the letters of the bottom line, returns the position after it.
static int DrawFooterWord (int x, int y, const char *word, const byte *colors)
{
	static const struct { char ch; const char *rows; } font[] =
	{
		{ 'A', ".##.#..######..##..#" }, { 'D', "###.#..##..##..####." }, { 'E', "#####...###.#...####" },
		{ 'L', "#...#...#...#...####" }, { 'M', "#...###.###.#.##...##...#" }, { 'N', "#..###.##.###..##..#" },
		{ 'R', "###.#..####.#.#.#..#" }, { 'S', ".####....##....####." }, { 'T', "#####..#....#....#....#.." }
	};

	for (; *word; word++)
		for (size_t i = 0; i < lengthof(font); i++)
			if (font[i].ch == *word)
			{
				const int width = (int) strlen(font[i].rows) / 5;

				for (int j = 0; j < width * 5; j++)
					if (font[i].rows[j] == '#')
						VWB_Bar(x + j % width, y + j / width, 1, 1, colors[j / width]);
				x += width + 1;
			}
	return x;
}

static void DrawFooterButton (byte glyph, int x, int y)
{
	SDL_Color color;

	for (int j = 0; j < PADMINI_SIZE * PADMINI_SIZE; j++)
		if (PadMiniPixel(glyph, j % PADMINI_SIZE, j / PADMINI_SIZE, &color))
			VWB_Bar(x + j % PADMINI_SIZE, y + j / PADMINI_SIZE, 1, 1, PadGlyphIndex(color));
}

// The original has it four pixels to the right of the middle.
#define FOOTERLEFT (BURGER ? 106 : 112)

// The screens with the saved games need a longer plaque. It is made from the one of the picture.
static void DrawFooterActions (void)
{
	enum { TOP = 192, WIDTH = 103, HEIGHT = 7, MORE = 94, START = (320 - WIDTH - MORE) / 2 };
	const int left = FOOTERLEFT + 1;
	static const struct { byte glyph; const char *key, *word; } actions[2][2] =
	{
		{ { GLYPH_FIRST + 2, "DEL", "DELETE" }, { GLYPH_FIRST + 3, "R", "RENAME" } },
		{ { GLYPH_FIRST + 2, NULL, "ERASE" }, { 0, NULL, NULL } }
	};
	byte source[HEIGHT][WIDTH], words[5], keys[5];

	for (int j = 0; j < HEIGHT; j++)
		for (int i = 0; i < WIDTH; i++)
			source[j][i] = VL_GetPixel(screenXofs + scaleFactor * (left + i), screenYofs + scaleFactor * (TOP + j));

	for (int j = 0; j < HEIGHT; j++)
		for (int i = 0; i < WIDTH + MORE; i++)
			VWB_Bar(START + i, TOP + j, 1, 1, source[j][i < WIDTH - 2 ? i : i < WIDTH + MORE - 2 ? WIDTH - 3 : i - MORE]);

	for (int j = 0; j < 5; j++)
	{
		words[j] = source[1 + j][126 - 113];		// the first line of the M
		keys[j] = BURGER ? WHITE : HIGHLIGHT;
	}

	int x = START + WIDTH + 2;
	for (const auto &action : actions[footeractions - 1])
	{
		if (footerstate > 0 && action.glyph)
		{
			DrawFooterButton(action.glyph, x, TOP + 1);
			x += PADMINI_SIZE + 2;
		}
		else if (action.key)
			x = DrawFooterWord(x, TOP + 1, action.key, keys) + 1;
		else
			continue;
		x = DrawFooterWord(x, TOP + 1, action.word, words) + 5;
	}
}

void VWB_DrawPic (int x, int y, int chunknum)
{
	int	picnum = chunknum - STARTPICS;
	unsigned width,height;

	x &= ~7;

	width = pictable[picnum].width;
	height = pictable[picnum].height;
	if (BURGER && (chunknum == C_MOUSELBACKPIC || height >= 48))
		x = chunknum == C_MOUSELBACKPIC ? FOOTERLEFT : (320 - width) / 2;

	VL_MemToScreen (grsegs[chunknum],width,height,x,y);

	// The bottom line of the menus: show the pad buttons instead of the keys.
	if (chunknum == C_MOUSELBACKPIC)
	{
		footerstate = IN_PadActive() ? 1 + IN_PadStyle() : 0;
		if (footerstate)
		{
			static const struct { int x, width, glyphx; byte glyph; } icons[] =
			{
				{ 4, 8, 6, GLYPH_DPAD }, { 32, 9, 35, GLYPH_FIRST }, { 69, 14, 77, GLYPH_FIRST + 1 }
			};

			// The tips of the arrow are in the frame, cover them with the pixels beside them.
			VWB_Bar(x + 8, y + 8, 1, 1, VL_GetPixel(screenXofs + scaleFactor * (x + 7), screenYofs + scaleFactor * (y + 8)));
			VWB_Bar(x + 8, y + 14, 1, 1, VL_GetPixel(screenXofs + scaleFactor * (x + 7), screenYofs + scaleFactor * (y + 14)));

			for (size_t i = 0; i < lengthof(icons); i++)
			{
				VWB_Bar(x + icons[i].x, y + 9, icons[i].width, 5, 0);
				DrawFooterButton(icons[i].glyph, x + icons[i].glyphx, y + 9);
			}
		}
		if (footeractions)
			DrawFooterActions();
	}
}

// Draws the bottom line again. The picture has empty lines at the top that would cover the menu window.
void VWB_DrawFooter (void)
{
	enum { TOP = 184, WIDTH = 104, HEIGHT = 7 };
	const int left = FOOTERLEFT;
	byte above[HEIGHT][WIDTH];

	for (int j = 0; j < HEIGHT; j++)
		for (int i = 0; i < WIDTH; i++)
			above[j][i] = VL_GetPixel(screenXofs + scaleFactor * (left + i), screenYofs + scaleFactor * (TOP + j));
	VWB_DrawPic(112, TOP, C_MOUSELBACKPIC);
	for (int j = 0; j < HEIGHT; j++)
		for (int i = 0; i < WIDTH; i++)
			VWB_Bar(left + i, TOP + j, 1, 1, above[j][i]);
}

// Redraws the bottom line of the current menu if the player switched between pad and keyboard.
void VWB_RefreshFooter (void)
{
	if (footerstate >= 0 && footerstate != (IN_PadActive() ? 1 + IN_PadStyle() : 0) && grsegs[C_MOUSELBACKPIC])
	{
		VWB_DrawFooter();
		VW_UpdateScreen();
	}
}

void VWB_DrawPicScaledCoord (int scx, int scy, int chunknum)
{
	int	picnum = chunknum - STARTPICS;
	unsigned width,height;

	width = pictable[picnum].width;
	height = pictable[picnum].height;

    VL_MemToScreenScaledCoord (grsegs[chunknum],width,height,scx,scy);
}


void VWB_Bar (int x, int y, int width, int height, int color)
{
	VW_Bar (x,y,width,height,color);
}

void VWB_Plot (int x, int y, int color)
{
    if(scaleFactor == 1 && !screenXofs && !screenYofs)
        VW_Plot(x,y,color);
    else
        VW_Bar(x, y, 1, 1, color);
}

void VWB_Hlin (int x1, int x2, int y, int color)
{
    if(scaleFactor == 1 && !screenXofs && !screenYofs)
    	VW_Hlin(x1,x2,y,color);
    else
        VW_Bar(x1, y, x2-x1+1, 1, color);
}

void VWB_Vlin (int y1, int y2, int x, int color)
{
    if(scaleFactor == 1 && !screenXofs && !screenYofs)
		VW_Vlin(y1,y2,x,color);
    else
        VW_Bar(x, y1, 1, y2-y1+1, color);
}


/*
=============================================================================

						WOLFENSTEIN STUFF

=============================================================================
*/

/*
=====================
=
= LatchDrawPic
=
=====================
*/

void LatchDrawPic (unsigned x, unsigned y, unsigned picnum)
{
	VL_LatchToScreen (latchpics[2+picnum-LATCHPICS_LUMP_START], x*8, y);
}

void LatchDrawPicScaledCoord (unsigned scx, unsigned scy, unsigned picnum)
{
	VL_LatchToScreenScaledCoord (latchpics[2+picnum-LATCHPICS_LUMP_START], scx*8, scy);
}


//==========================================================================

void FreeLatchMem()
{
    int i;
    for(i = 0; i < 2 + LATCHPICS_LUMP_END - LATCHPICS_LUMP_START; i++)
    {
        SDL_DestroySurface(latchpics[i]);
        latchpics[i] = NULL;
    }
}

/*
===================
=
= LoadLatchMem
=
===================
*/

void LoadLatchMem (void)
{
	int	i,width,height,start,end;
	byte *src;
	SDL_Surface *surf;

//
// tile 8s
//
    surf = SDL_CreateSurface(8*8, ((NUMTILE8 + 7) / 8) * 8,
        SDL_PIXELFORMAT_INDEX8);
    if(surf == NULL)
    {
        Quit("Unable to create surface for tiles!");
    }
    SDL_Palette *pal = SDL_CreatePalette(256);
    SDL_SetPaletteColors(pal, gamepal, 0, 256);
    SDL_SetSurfacePalette(surf, pal);
    SDL_DestroyPalette(pal);

	latchpics[0] = surf;
	CA_CacheGrChunk (STARTTILE8);
	src = grsegs[STARTTILE8];

	for (i=0;i<NUMTILE8;i++)
	{
		VL_MemToLatch (src, 8, 8, surf, (i & 7) * 8, (i >> 3) * 8);
		src += 64;
	}
	UNCACHEGRCHUNK (STARTTILE8);

	latchpics[1] = NULL;  // not used

//
// pics
//
	start = LATCHPICS_LUMP_START;
	end = LATCHPICS_LUMP_END;

	for (i=start;i<=end;i++)
	{
                if (gamelayout->gfxmap[i] == -1)
                        continue;               // not in this version

		width = pictable[i-STARTPICS].width;
		height = pictable[i-STARTPICS].height;
		surf = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_INDEX8);
        if(surf == NULL)
        {
            Quit("Unable to create surface for picture!");
        }
        SDL_Palette *pal = SDL_CreatePalette(256);
        SDL_SetPaletteColors(pal, gamepal, 0, 256);
        SDL_SetSurfacePalette(surf, pal);
        SDL_DestroyPalette(pal);

		latchpics[2+i-start] = surf;
		CA_CacheGrChunk (i);
		VL_MemToLatch (grsegs[i], width, height, surf, 0, 0);
		UNCACHEGRCHUNK(i);
	}
}

//==========================================================================

/*
===================
=
= FizzleFade
=
= returns true if aborted
=
= It uses maximum-length Linear Feedback Shift Registers (LFSR) counters.
= You can find a list of them with lengths from 3 to 168 at:
= http://www.xilinx.com/support/documentation/application_notes/xapp052.pdf
= Many thanks to Xilinx for this list!!!
=
===================
*/

// XOR masks for the pseudo-random number sequence starting with n=17 bits
static const uint32_t rndmasks[] = {
                    // n    XNOR from (starting at 1, not 0 as usual)
    0x00012000,     // 17   17,14
    0x00020400,     // 18   18,11
    0x00040023,     // 19   19,6,2,1
    0x00090000,     // 20   20,17
    0x00140000,     // 21   21,19
    0x00300000,     // 22   22,21
    0x00420000,     // 23   23,18
    0x00e10000,     // 24   24,23,22,17
    0x01200000,     // 25   25,22      (this is enough for 8191x4095)
};

static unsigned int rndbits_y;
static unsigned int rndmask;

extern SDL_Color curpal[256];

// Returns the number of bits needed to represent the given value
static int log2_ceil(uint32_t x)
{
    int n = 0;
    uint32_t v = 1;
    while(v < x)
    {
        n++;
        v <<= 1;
    }
    return n;
}

void VH_Startup()
{
    int rndbits_x = log2_ceil(screenWidth);
    rndbits_y = log2_ceil(screenHeight);

    int rndbits = rndbits_x + rndbits_y;
    if(rndbits < 17)
        rndbits = 17;       // no problem, just a bit slower
    else if(rndbits > 25)
        rndbits = 25;       // fizzle fade will not fill whole screen

    rndmask = rndmasks[rndbits - 17];
}

boolean FizzleFade (SDL_Surface *source, int x1, int y1,
    unsigned width, unsigned height, unsigned frames, boolean abortable)
{
    unsigned x, y, frame, pixperframe;
    int32_t  rndval = 0, lastrndval;
    int      first = 1;

    VL_UpdateScreenSurface();
    lastrndval = 0;
    pixperframe = width * height / frames;

    IN_StartAck ();

    frame = GetTimeCount();
    byte *srcptr = VL_LockSurface(source);
    if(srcptr == NULL) return false;

    do
    {
        IN_ProcessEvents();

        if(abortable && IN_CheckAck ())
        {
            VL_UnlockSurface(source);
            SDL_BlitSurface(source, NULL, screen, NULL);
            VL_Flip();
            return true;
        }

        byte *destptr = VL_LockSurface(screen);

        if(destptr != NULL)
        {
            rndval = lastrndval;

            // When using double buffering, we have to copy the pixels of the last AND the current frame.
            // Only for the first frame, there is no "last frame"
            for(int i = first; i < 2; i++)
            {
                for(unsigned p = 0; p < pixperframe; p++)
                {
                    //
                    // seperate random value into x/y pair
                    //

                    x = rndval >> rndbits_y;
                    y = rndval & ((1 << rndbits_y) - 1);

                    //
                    // advance to next random element
                    //

                    rndval = (rndval >> 1) ^ (rndval & 1 ? 0 : rndmask);

                    if(x >= width || y >= height)
                    {
                        if(rndval == 0)     // entire sequence has been completed
                            goto finished;
                        p--;
                        continue;
                    }

                    //
                    // copy one pixel
                    //

                        byte col = *(srcptr + (y1 + y) * source->pitch + x1 + x);
                        const uint32_t fullcol = SDL_MapSurfaceRGB(screen, curpal[col].r, curpal[col].g, curpal[col].b);
                        const int bpp = SDL_BYTESPERPIXEL(screen->format);
                        memcpy(destptr + (y1 + y) * screen->pitch + (x1 + x) * bpp,
                            &fullcol, bpp);

                    if(rndval == 0)		// entire sequence has been completed
                        goto finished;
                }

                if(!i || first) lastrndval = rndval;
            }

            // If there is no double buffering, we always use the "first frame" case
            first = 0;

            VL_UnlockSurface(screen);
            VL_Flip();
        }
        else
        {
            // No surface, so only enhance rndval
            for(int i = first; i < 2; i++)
            {
                for(unsigned p = 0; p < pixperframe; p++)
                {
                    rndval = (rndval >> 1) ^ (rndval & 1 ? 0 : rndmask);
                    if(rndval == 0)
                        goto finished;
                }
            }
        }

        frame++;
        Delay(frame - GetTimeCount());        // don't go too fast
    } while (1);

finished:
    VL_UnlockSurface(source);
    VL_UnlockSurface(screen);
    SDL_BlitSurface(source, NULL, screen, NULL);
    VL_Flip();
    return false;
}
