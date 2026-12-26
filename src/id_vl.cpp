// ID_VL.C

#include <string.h>
#include "wl_def.h"
#include "port.h"

// Uncomment the following line, if you get destination out of bounds
// assertion errors and want to ignore them during debugging
//#define IGNORE_BAD_DEST

#define assert_ret(x) assert(x)

boolean fullscreen = false;
boolean aspect = true; // [FG] aspect ratio correction
unsigned screenWidth = 640;
unsigned screenHeight = 400;
int screenBits = -1;      // use "best" color depth according to libSDL

SDL_Window *window;
SDL_Renderer *renderer;
static SDL_Texture *texture;
static boolean shown;               // the texture has the picture of the last flip
static Uint64 lastpresent;

SDL_Surface *screen = NULL;
unsigned screenPitch;

SDL_Surface *screenBuffer = NULL;
unsigned bufferPitch;

SDL_Surface *curSurface = NULL;
unsigned curPitch;

unsigned scaleFactor;
unsigned screenXofs;
boolean customsize = false;     // --res or --resf was used

boolean	 screenfaded;

SDL_Color palette1[256], palette2[256];
SDL_Color curpal[256];


#define CASSERT(x) extern int ASSERT_COMPILE[((x) != 0) * 2 - 1];
#define RGB(r, g, b) {(r)*255/63, (g)*255/63, (b)*255/63, 255}

static const SDL_Color wolfpal[]={
    #include "wolfpal.inc"
};

static const SDL_Color sodpal[]={
    #include "sodpal.inc"
};

SDL_Color gamepal[256];     // copied from the palette of the game version in VL_SetVGAPlaneMode()

CASSERT(lengthof(wolfpal) == 256)
CASSERT(lengthof(sodpal) == 256)

//===========================================================================


/*
=======================
=
= VL_Shutdown
=
=======================
*/

void	VL_Shutdown (void)
{
	SDL_DestroySurface(screenBuffer);
	SDL_DestroySurface(screen);
	screenBuffer = screen = curSurface = NULL;

	shown = false;
	SDL_DestroyTexture(texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	texture = NULL;
	renderer = NULL;
	window = NULL;
}


/*
=======================
=
= VL_SetVGAPlaneMode
=
=======================
*/

// Creates the window and the renderer, or renames the window if it exists already.
void VL_CreateWindow (const char *title)
{
    if (window)
    {
        SDL_SetWindowTitle(window, title);
        return;
    }

    int width, height;

    VL_GetWindowedSize(&width, &height);
    window = SDL_CreateWindow(title, width, height,
                              SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_RESIZABLE |
                              (fullscreen ? SDL_WINDOW_FULLSCREEN : 0));
    if (window)
        renderer = SDL_CreateRenderer(window, NULL);
    if (window && !renderer)
        renderer = SDL_CreateRenderer(window, "software");
    if (!renderer)
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, SDL_GetError(), NULL);
        exit(1);
    }
    SDL_SetRenderVSync(renderer, 1);
    SDL_SetWindowMinimumSize(window, 320, 240);
    printf("Renderer: %s\n", SDL_GetRendererName(renderer));
}

// Creates the frame buffers for the current screenWidth and screenHeight.
static void CreateBuffers (void)
{
    // [FG] aspect ratio correction
    const int actualHeight = aspect ? (6 * screenHeight / 5) : screenHeight;
    const SDL_PixelFormat pixel_format = SDL_GetWindowPixelFormat(window);

    SDL_SetRenderLogicalPresentation(renderer, screenWidth, actualHeight,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);

    texture = SDL_CreateTexture(renderer, pixel_format, SDL_TEXTUREACCESS_STREAMING,
                                screenWidth, screenHeight);
    screen = SDL_CreateSurface(screenWidth, screenHeight, pixel_format);
    // [FG] paletted frame buffer
    screenBuffer = SDL_CreateSurface(screenWidth, screenHeight, SDL_PIXELFORMAT_INDEX8);

    SDL_Palette *const sdlpal = SDL_CreatePalette(256);
    if (!texture || !screen || !screenBuffer || !sdlpal
        || !SDL_SetPaletteColors(sdlpal, curpal, 0, 256)
        || !SDL_SetSurfacePalette(screenBuffer, sdlpal))
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, PROJECT_STRING, SDL_GetError(), NULL);
        exit(1);
    }
    SDL_DestroyPalette(sdlpal);

    // Sharp pixels of even size at any window size.
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_PIXELART);
    screenBits = SDL_BITSPERPIXEL(pixel_format);
    SDL_FillSurfaceRect(screen, NULL, 0);
    SDL_FillSurfaceRect(screenBuffer, NULL, 0);

    screenPitch = screen->pitch;
    bufferPitch = screenBuffer->pitch;

    curSurface = screenBuffer;
    curPitch = bufferPitch;

    scaleFactor = screenWidth/320;
    if(screenHeight/200 < scaleFactor) scaleFactor = screenHeight/200;
    screenXofs = customsize ? 0 : (screenWidth - 320 * scaleFactor) / 2;

    pixelangle = (short *) malloc(screenWidth * sizeof(short));
    CHECKMALLOCRESULT(pixelangle);
    wallheight = (int *) malloc(screenWidth * sizeof(int));
    CHECKMALLOCRESULT(wallheight);
}

// Sets screenWidth and screenHeight for a multiple of 320x200, wider for a wide screen.
void VL_PickSize (int newscale)
{
    screenWidth = 320 * newscale;
    screenHeight = 200 * newscale;
    aspect = true;
    customsize = false;

    if (port_widescreen)
    {
        const SDL_DisplayID display = window ? SDL_GetDisplayForWindow(window) : SDL_GetPrimaryDisplay();
        const SDL_DisplayMode *const mode = SDL_GetDesktopDisplayMode(display);
        const double ratio = mode && mode->h ? (double) mode->w / mode->h : 16.0 / 9.0;

        // The 200 lines are 240 square pixels high. The sides are multiples of 8 for the view.
        const int width = (int) (240 * newscale * SDL_min(ratio, 2.4)) & ~15;
        if (width > (int) screenWidth)
            screenWidth += (width - screenWidth) & ~15;
    }
}

// Without the data of Wolfenstein 3D
void VL_OpenScreen (const char *title)
{
    if (!customsize)
        VL_PickSize(port_scale);
    VL_CreateWindow(title);
    CreateBuffers();
}

void	VL_SetVGAPlaneMode (void)
{
    memcpy (gamepal, gamelayout->spear ? sodpal : wolfpal, sizeof(gamepal));
    memcpy (curpal, gamepal, sizeof(curpal));

    // The second icon is the one for Spear of Destiny, see dist/wolf3dport.rc
    if (gamelayout->spear)
        SDL_SetHint(SDL_HINT_WINDOWS_INTRESOURCE_ICON, "2");
    VL_OpenScreen(gamelayout->spear ? "Spear of Destiny Classic Redux" : PROJECT_NAME);
}

// In window mode the resolution changes the detail, not the size of the window.
void VL_GetWindowedSize (int *width, int *height)
{
    SDL_Rect usable;
    const SDL_DisplayID display = window ? SDL_GetDisplayForWindow(window) : SDL_GetPrimaryDisplay();

    // The shape of the picture with 3/4 of the height of the desktop
    const double ratio = aspect ? screenWidth / (screenHeight * 1.2) : (double) screenWidth / screenHeight;

    *height = 720;
    if (SDL_GetDisplayUsableBounds(display, &usable))
        *height = SDL_min(usable.h * 3 / 4, (int) (usable.w * 0.9 / ratio));
    *width = (int) (*height * ratio);
}

// Switches to scale times 320x200. The caller has to draw the screen again.
void VL_ChangeResolution (int newscale)
{
    VL_PickSize(newscale);

    shown = false;
    SDL_DestroyTexture(texture);
    SDL_DestroySurface(screen);
    SDL_DestroySurface(screenBuffer);
    free(pixelangle);
    free(wallheight);

    CreateBuffers();

    if (!fullscreen)
    {
        int width, height, oldwidth, oldheight;

        // Only the shape matters, the player may have chosen the size.
        VL_GetWindowedSize(&width, &height);
        SDL_GetWindowSize(window, &oldwidth, &oldheight);
        if (abs(oldheight * width / height - oldwidth) > 16)
            SDL_SetWindowSize(window, width, height);
    }
}

void VL_SetResolution (int newscale)
{
    VL_ChangeResolution(newscale);
    VH_Startup();               // the fade effect depends on the size
    NewViewSize(viewsize);
}

/*
=============================================================================

						PALETTE OPS

		To avoid snow, do a WaitVBL BEFORE calling these

=============================================================================
*/

/*
=================
=
= VL_ConvertPalette
=
=================
*/

void VL_ConvertPalette(byte *srcpal, SDL_Color *destpal, int numColors)
{
    for(int i=0; i<numColors; i++)
    {
        destpal[i].r = *srcpal++ * 255 / 63;
        destpal[i].g = *srcpal++ * 255 / 63;
        destpal[i].b = *srcpal++ * 255 / 63;
    }
}

/*
=================
=
= VL_FillPalette
=
=================
*/

void VL_FillPalette (int red, int green, int blue)
{
    int i;
    SDL_Color pal[256];

    for(i=0; i<256; i++)
    {
        pal[i].r = red;
        pal[i].g = green;
        pal[i].b = blue;
    }

    VL_SetPalette(pal, true);
}

//===========================================================================

/*
=================
=
= VL_GetColor
=
=================
*/

void VL_GetColor	(int color, int *red, int *green, int *blue)
{
    SDL_Color *col = &curpal[color];
    *red = col->r;
    *green = col->g;
    *blue = col->b;
}

//===========================================================================

/*
 =================
 =
 = VL_Flip
 =
 =================
 */

// IOANCH: major thanks to http://sandervanderburg.blogspot.ro/2014/05/rendering-8-bit-palettized-surfaces-in.html
static void Present (void)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
    lastpresent = SDL_GetTicks();
}

void VL_Flip()
{
    SDL_UpdateTexture(texture, NULL, screen->pixels, screen->pitch);
    shown = true;
    Present();
}

// The Steam overlay is drawn into the pictures of the game, so it only moves when the game sends
// new ones. The menus and texts stand still, there the last picture is sent again and again.
void VL_KeepAlive (void)
{
    if (shown && SDL_GetTicks() - lastpresent >= 4)
        Present();
}

void VL_Delay (int ms)
{
    const Uint64 end = SDL_GetTicks() + (ms > 0 ? ms : 0);

    VL_KeepAlive();
    if (ms <= 20)                   // the short waits are in loops
    {
        SDL_Delay(ms > 0 ? ms : 0);
        return;
    }
    for (Uint64 now; (now = SDL_GetTicks()) < end; )
    {
        SDL_Delay(end - now < 5 ? (Uint32) (end - now) : 5);
        if (end > SDL_GetTicks() + 20)      // waiting for the screen must not take too long
            VL_KeepAlive();
    }
}

//===========================================================================

/*
=================
=
= VL_SetPalette
=
=================
*/

void VL_SetPalette (SDL_Color *palette, bool forceupdate)
{
    memcpy(curpal, palette, sizeof(SDL_Color) * 256);

    SDL_Palette *pal = SDL_CreatePalette(256);
    SDL_SetPaletteColors(pal, curpal, 0, 256);
    SDL_SetSurfacePalette(curSurface, pal);
    SDL_DestroyPalette(pal);

    if(forceupdate)
    {
        SDL_BlitSurface(curSurface, NULL, screen, NULL);
        VL_Flip();
    }
}


//===========================================================================

/*
=================
=
= VL_GetPalette
=
=================
*/

void VL_GetPalette (SDL_Color *palette)
{
    memcpy(palette, curpal, sizeof(SDL_Color) * 256);
}


//===========================================================================

/*
=================
=
= VL_FadeOut
=
= Fades the current palette to the given color in the given number of steps
=
=================
*/

void VL_FadeOut (int start, int end, int red, int green, int blue, int steps)
{
	int		    i,j,orig,delta;
	SDL_Color   *origptr, *newptr;

    red = red * 255 / 63;
    green = green * 255 / 63;
    blue = blue * 255 / 63;

	VL_WaitVBL(1);
	VL_GetPalette(palette1);
	memcpy(palette2, palette1, sizeof(SDL_Color) * 256);

//
// fade through intermediate frames
//
	for (i=0;i<steps;i++)
	{
		origptr = &palette1[start];
		newptr = &palette2[start];
		for (j=start;j<=end;j++)
		{
			orig = origptr->r;
			delta = red-orig;
			newptr->r = orig + delta * i / steps;
			orig = origptr->g;
			delta = green-orig;
			newptr->g = orig + delta * i / steps;
			orig = origptr->b;
			delta = blue-orig;
			newptr->b = orig + delta * i / steps;
			origptr++;
			newptr++;
		}

		VL_SetPalette (palette2, true);
	}

//
// final color
//
	VL_FillPalette (red,green,blue);

	screenfaded = true;
}


/*
=================
=
= VL_FadeIn
=
=================
*/

void VL_FadeIn (int start, int end, SDL_Color *palette, int steps)
{
	int i,j,delta;

	VL_WaitVBL(1);
	VL_GetPalette(palette1);
	memcpy(palette2, palette1, sizeof(SDL_Color) * 256);

//
// fade through intermediate frames
//
	for (i=0;i<steps;i++)
	{
		for (j=start;j<=end;j++)
		{
			delta = palette[j].r-palette1[j].r;
			palette2[j].r = palette1[j].r + delta * i / steps;
			delta = palette[j].g-palette1[j].g;
			palette2[j].g = palette1[j].g + delta * i / steps;
			delta = palette[j].b-palette1[j].b;
			palette2[j].b = palette1[j].b + delta * i / steps;
		}

		VL_SetPalette(palette2, true);
	}

//
// final color
//
	VL_SetPalette (palette, true);
	screenfaded = false;
}

/*
=============================================================================

							PIXEL OPS

=============================================================================
*/

byte *VL_LockSurface(SDL_Surface *surface)
{
    if(SDL_MUSTLOCK(surface))
    {
        if(!SDL_LockSurface(surface))
            return NULL;
    }
    return (byte *) surface->pixels;
}

void VL_UnlockSurface(SDL_Surface *surface)
{
    if(SDL_MUSTLOCK(surface))
    {
        SDL_UnlockSurface(surface);
    }
}

/*
=================
=
= VL_Plot
=
=================
*/

void VL_Plot (int x, int y, int color)
{
    byte *ptr;

    assert(x >= 0 && (unsigned) x < screenWidth
            && y >= 0 && (unsigned) y < screenHeight
            && "VL_Plot: Pixel out of bounds!");

    ptr = VL_LockSurface(curSurface);
    if(ptr == NULL) return;

    ptr[y * curPitch + x] = color;

    VL_UnlockSurface(curSurface);
}

/*
=================
=
= VL_GetPixel
=
=================
*/

byte VL_GetPixel (int x, int y)
{
    byte *ptr;
    byte col;

    assert_ret(x >= 0 && (unsigned) x < screenWidth
            && y >= 0 && (unsigned) y < screenHeight
            && "VL_GetPixel: Pixel out of bounds!");

    ptr = VL_LockSurface(curSurface);
    if(ptr == NULL) return 0;

    col = ((byte *) curSurface->pixels)[y * curPitch + x];

    VL_UnlockSurface(curSurface);

    return col;
}


/*
=================
=
= VL_Hlin
=
=================
*/

void VL_Hlin (unsigned x, unsigned y, unsigned width, int color)
{
    byte *ptr;

    assert(x >= 0 && x + width <= screenWidth
            && y >= 0 && y < screenHeight
            && "VL_Hlin: Destination rectangle out of bounds!");

    ptr = VL_LockSurface(curSurface);
    if(ptr == NULL) return;

    memset(ptr + y * curPitch + x, color, width);

    VL_UnlockSurface(curSurface);
}


/*
=================
=
= VL_Vlin
=
=================
*/

void VL_Vlin (int x, int y, int height, int color)
{
	byte *ptr;

	assert(x >= 0 && (unsigned) x < screenWidth
			&& y >= 0 && (unsigned) y + height <= screenHeight
			&& "VL_Vlin: Destination rectangle out of bounds!");

	ptr = VL_LockSurface(curSurface);
	if(ptr == NULL) return;

	ptr += y * curPitch + x;

	while (height--)
	{
		*ptr = color;
		ptr += curPitch;
	}

	VL_UnlockSurface(curSurface);
}


/*
=================
=
= VL_Bar
=
=================
*/

void VL_BarScaledCoord (int scx, int scy, int scwidth, int scheight, int color)
{
	byte *ptr;

	assert(scx >= 0 && (unsigned) scx + scwidth <= screenWidth
			&& scy >= 0 && (unsigned) scy + scheight <= screenHeight
			&& "VL_BarScaledCoord: Destination rectangle out of bounds!");

	ptr = VL_LockSurface(curSurface);
	if(ptr == NULL) return;

	ptr += scy * curPitch + scx;

	while (scheight--)
	{
		memset(ptr, color, scwidth);
		ptr += curPitch;
	}
	VL_UnlockSurface(curSurface);
}

/*
============================================================================

							MEMORY OPS

============================================================================
*/

/*
=================
=
= VL_MemToLatch
=
=================
*/

void VL_MemToLatch(byte *source, int width, int height,
    SDL_Surface *destSurface, int x, int y)
{
    byte *ptr;
    int xsrc, ysrc, pitch;

    assert(x >= 0 && (unsigned) x + width <= screenWidth
            && y >= 0 && (unsigned) y + height <= screenHeight
            && "VL_MemToLatch: Destination rectangle out of bounds!");

    ptr = VL_LockSurface(destSurface);
    if(ptr == NULL) return;

    pitch = destSurface->pitch;
    ptr += y * pitch + x;
    for(ysrc = 0; ysrc < height; ysrc++)
    {
        for(xsrc = 0; xsrc < width; xsrc++)
        {
            ptr[ysrc * pitch + xsrc] = source[(ysrc * (width >> 2) + (xsrc >> 2))
                + (xsrc & 3) * (width >> 2) * height];
        }
    }
    VL_UnlockSurface(destSurface);
}

//===========================================================================


/*
=================
=
= VL_MemToScreenScaledCoord
=
= Draws a block of data to the screen with scaling according to scaleFactor.
=
=================
*/

void VL_MemToScreenScaledCoord (byte *source, int width, int height, int destx, int desty)
{
    byte *ptr;
    int i, j, sci, scj;
    unsigned m, n;

    assert(destx >= 0 && destx + width * scaleFactor <= screenWidth
            && desty >= 0 && desty + height * scaleFactor <= screenHeight
            && "VL_MemToScreenScaledCoord: Destination rectangle out of bounds!");

    ptr = VL_LockSurface(curSurface);
    if(ptr == NULL) return;

    for(j = 0, scj = 0; j < height; j++, scj += scaleFactor)
    {
        for(i = 0, sci = 0; i < width; i++, sci += scaleFactor)
        {
            byte col = source[(j * (width >> 2) + (i >> 2)) + (i & 3) * (width >> 2) * height];
            for(m = 0; m < scaleFactor; m++)
            {
                for(n = 0; n < scaleFactor; n++)
                {
                    ptr[(scj + m + desty) * curPitch + sci + n + destx] = col;
                }
            }
        }
    }
    VL_UnlockSurface(curSurface);
}

/*
=================
=
= VL_MemToScreenScaledCoord
=
= Draws a part of a block of data to the screen.
= The block has the size origwidth*origheight.
= The part at (srcx, srcy) has the size width*height
= and will be painted to (destx, desty) with scaling according to scaleFactor.
=
=================
*/

void VL_MemToScreenScaledCoord (byte *source, int origwidth, int origheight, int srcx, int srcy,
                                int destx, int desty, int width, int height)
{
    byte *ptr;
    int i, j, sci, scj;
    unsigned m, n;

    assert(destx >= 0 && destx + width * scaleFactor <= screenWidth
            && desty >= 0 && desty + height * scaleFactor <= screenHeight
            && "VL_MemToScreenScaledCoord: Destination rectangle out of bounds!");

    ptr = VL_LockSurface(curSurface);
    if(ptr == NULL) return;

    for(j = 0, scj = 0; j < height; j++, scj += scaleFactor)
    {
        for(i = 0, sci = 0; i < width; i++, sci += scaleFactor)
        {
            byte col = source[((j + srcy) * (origwidth >> 2) + ((i + srcx) >>2 ))
                + ((i + srcx) & 3) * (origwidth >> 2) * origheight];

            for(m = 0; m < scaleFactor; m++)
            {
                for(n = 0; n < scaleFactor; n++)
                {
                    ptr[(scj + m + desty) * curPitch + sci + n + destx] = col;
                }
            }
        }
    }
    VL_UnlockSurface(curSurface);
}

//==========================================================================

/*
=================
=
= VL_LatchToScreen
=
=================
*/

void VL_LatchToScreenScaledCoord(SDL_Surface *source, int xsrc, int ysrc,
    int width, int height, int scxdest, int scydest)
{
	assert(scxdest >= 0 && scxdest + width * scaleFactor <= screenWidth
			&& scydest >= 0 && scydest + height * scaleFactor <= screenHeight
			&& "VL_LatchToScreenScaledCoord: Destination rectangle out of bounds!");

    {
        byte *src, *dest;
        unsigned srcPitch;
        int i, j, sci, scj;
        unsigned m, n;

        src = VL_LockSurface(source);
        if(src == NULL) return;

        srcPitch = source->pitch;

        dest = VL_LockSurface(curSurface);
        if(dest == NULL) return;

        for(j = 0, scj = 0; j < height; j++, scj += scaleFactor)
        {
            for(i = 0, sci = 0; i < width; i++, sci += scaleFactor)
            {
                byte col = src[(ysrc + j)*srcPitch + xsrc + i];
                for(m = 0; m < scaleFactor; m++)
                {
                    for(n = 0; n < scaleFactor; n++)
                    {
                        dest[(scydest + scj + m) * curPitch + scxdest + sci + n] = col;
                    }
                }
            }
        }
        VL_UnlockSurface(curSurface);
        VL_UnlockSurface(source);
    }
}

//===========================================================================

/*
=================
=
= VL_ScreenToScreen
=
=================
*/

void VL_ScreenToScreen (SDL_Surface *source, SDL_Surface *dest)
{
    SDL_BlitSurface(source, NULL, dest, NULL);
}
