// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Everything flat of the Macintosh and the Super Nintendo versions: the status bar, the weapon, the screens
// between the levels, and the pictures of the menus. These games had no menus like the PC, so the menus of the
// port are drawn here in their colors, with their weapon as the pointer.

#include <math.h>

#include "wl_def.h"
#include "port.h"
#include "burger.h"
#include "smooth.h"
#include "pc98.h"
#include "thinfont.h"

menucolors_t menucolors;

/*
=============================================================================

                                COLORS

=============================================================================
*/

int NearestColor (const SDL_Color *palette, int count, int r, int g, int b)
{
    int best = 0, distance = INT32_MAX;

    for (int i = 0; i < count; i++)
    {
        const int dr = palette[i].r - r, dg = palette[i].g - g, db = palette[i].b - b;
        const int d = dr * dr * 3 + dg * dg * 4 + db * db * 2;

        if (d < distance)
            best = i, distance = d;
    }
    return best;
}

static byte color (int r, int g, int b)
{
    return (byte) NearestColor (gamepal, 255, r, g, b);
}

/*
=============================================================================

                                CANVAS

The screens between the levels have another size than the ones of the PC. They are put together here and then
stretched over the screen.

=============================================================================
*/

static void present (void);
static std::vector<byte> canvas;
static int canvaswidth, canvasheight;

static void newcanvas (int width, int height, byte fill)
{
    canvaswidth = width;
    canvasheight = height;
    canvas.assign (width * height, fill);
}

static void paste (const bpicture_t &picture, int left, int top)
{
    for (int y = 0; y < picture.height; y++)
        for (int x = 0; x < picture.width; x++)
        {
            const int i = y * picture.width + x, dx = left + x, dy = top + y;

            if (dx >= 0 && dy >= 0 && dx < canvaswidth && dy < canvasheight && (picture.mask.empty () || picture.mask[i]))
                canvas[dy * canvaswidth + dx] = picture.pixels[i];
        }
}

void Burger_Present (const bpicture_t &picture)
{
    newcanvas (picture.width, picture.height, 0);
    paste (picture, 0, 0);
    present ();
}

// Puts a small picture into a larger one
static void mix (bpicture_t *out, const bpicture_t &picture, int left, int top)
{
    for (int y = 0; y < picture.height; y++)
        for (int x = 0; x < picture.width; x++)
        {
            const int i = y * picture.width + x;

            if (top + y < out->height && left + x >= 0 && left + x < out->width && (picture.mask.empty () || picture.mask[i]))
                out->pixels[(top + y) * out->width + left + x] = picture.pixels[i];
        }
}

static void present (void)
{
    byte *const screen = VL_LockSurface (curSurface);
    // The pictures of the Macintosh have the shape of its screen
    const int width = 320 * scaleFactor, height = MACGAME ? screenHeight : 200 * scaleFactor;

    if (screen == NULL)
        return;
    for (unsigned y = 0; y < screenHeight; y++)
    {
        memset (screen + y * curPitch, canvas[0], screenWidth);
        if ((int) y < height)
            for (int x = 0; x < width; x++)
                screen[y * curPitch + screenXofs + x]
                    = canvas[(y * canvasheight / height) * canvaswidth + x * canvaswidth / width];
    }
    VL_UnlockSurface (curSurface);
    VW_UpdateScreen ();
}

// Puts a picture on the game screen. The pixels of the Super Nintendo are wider.
// Its pixels on a screen where the ones of 320x200 are 1.2 times as high as wide
#define WIDER (8 / 7.0 * 1.2)
#define SNESSCALE (ProjectionWidth () / (224 * WIDER))     // the height of one of its pixels in the view
static void draw (const bpicture_t &picture, double left, double top, double scale, double wider = 1)
{
    byte *const screen = VL_LockSurface (curSurface);

    if (screen == NULL)
        return;
    const int x0 = (int) lround (left), y0 = (int) lround (top);
    const int width = (int) lround (picture.width * scale * wider), height = (int) lround (picture.height * scale);

    static std::vector<int> columns;                            // in the picture, for every one on the screen
    const int first = SDL_max (-x0, 0), end = SDL_min (width, (int) screenWidth - x0);

    columns.clear ();
    for (int x = first; x < end; x++)
        columns.push_back (SDL_min ((int) ((x + 0.5) / (scale * wider)), picture.width - 1));

    // Row by row, and a row of the picture is only looked at once
    static std::vector<byte> pixels;
    static std::vector<std::pair<int, int> > runs;              // without a hole in between: first column and length
    int last = -1;

    for (int y = SDL_max (-y0, 0); y < height && y0 + y < (int) screenHeight; y++)
    {
        const int row = SDL_min ((int) ((y + 0.5) / scale), picture.height - 1) * picture.width;
        byte *const line = screen + (y0 + y) * curPitch + x0 + first;

        if (row != last)
        {
            last = row;
            pixels.resize (columns.size ());
            runs.clear ();
            for (size_t i = 0; i < columns.size (); i++)
            {
                pixels[i] = picture.pixels[row + columns[i]];
                if (!picture.mask.empty () && !picture.mask[row + columns[i]])
                    continue;
                if (!runs.empty () && runs.back ().first + runs.back ().second == (int) i)
                    runs.back ().second++;
                else
                    runs.push_back (std::make_pair ((int) i, 1));
            }
        }
        for (size_t i = 0; i < runs.size (); i++)
            memcpy (line + runs[i].first, &pixels[runs[i].first], runs[i].second);
    }
    VL_UnlockSurface (curSurface);
}

/*
=============================================================================

                                STATUS BAR

=============================================================================
*/

enum { H_FACES = 0, H_KEYS = 10, H_WEAPONS = 12, H_DIGITS = 36, H_BAR = 46, H_BONUSDIGITS = 47 };

// The set with more detail if the screen has it
static const bpicture_t &hud (int number, double *scale, int *left = NULL, int *top = NULL)
{
    static bpicture_t shapes[2][H_BONUSDIGITS];
    static int offsets[2][H_BONUSDIGITS][2];
    static bool loaded[2][H_BONUSDIGITS];
    const int fine = scaleFactor > 1;
    bpicture_t &shape = shapes[fine][number];

    if (!loaded[fine][number])
    {
        loaded[fine][number] = true;
        if (number >= H_WEAPONS && number < H_DIGITS)
            shape = Burger_HudShape (fine ? 2 : 0, number, &offsets[fine][number][0], &offsets[fine][number][1]);
        else
            shape = Burger_HudShape (fine ? 2 : 0, number, NULL, NULL);
    }
    if (left)
    {
        *left = offsets[fine][number][0];
        *top = offsets[fine][number][1];
    }
    *scale = fine ? scaleFactor / 2.0 : scaleFactor;
    return shape;
}

static void hudshape (int number, int left, int top)
{
    double scale;
    const bpicture_t &shape = hud (number, &scale);

    draw (shape, (screenWidth - 320.0 * scaleFactor) / 2 + left * (int) scaleFactor, screenHeight - (200 - top) * (int) scaleFactor, scale);
}

static void hudnumber (int number, int left, int top, int digits)
{
    char text[16];

    // The Macintosh fills the empty places with zeros
    snprintf (text, sizeof(text), "%0*d", digits, number);
    for (int i = 0; text[i]; i++)
        if (text[i] != '-')
            hudshape (H_DIGITS + text[i] - '0', left + 8 * i, top);
}

// Here it is put together with the pixels of the Super Nintendo and then drawn as a whole.
static void putnumber (bpicture_t *bar, int number, int left, int digits)
{
    char text[16];

    snprintf (text, sizeof(text), "%*d", digits, number);
    for (int i = 0; text[i]; i++)
        if (text[i] != ' ')
            mix (bar, Burger_HudShape (0, H_DIGITS + text[i] - '0', NULL, NULL), left + 8 * i, 12);
}

static void drawsnesstatus (void)
{
    static bpicture_t empty;
    const bmapinfo_t &info = bdata.episodes[gamestate.episode].maps[gamestate.mapon];
    const int ammo = gamestate.weapon == wp_flamethrower ? bstate.gas : gamestate.weapon == wp_launcher ? bstate.missiles : gamestate.ammo;

    if (empty.width == 0)
        empty = Burger_HudShape (0, H_BAR, NULL, NULL);
    bpicture_t bar = empty;
    putnumber (&bar, info.scenario, 4, 1);
    putnumber (&bar, info.floor, 20, 1);
    putnumber (&bar, gamestate.score % 1000000, 32, 6);
    putnumber (&bar, bstate.treasure, 88, 2);
    mix (&bar, Burger_HudShape (0, H_FACES + (gamestate.health > 0 ? bstate.faceframe : 9), NULL, NULL), 112, 0);
    mix (&bar, Burger_HudShape (0, H_BONUSDIGITS + SDL_clamp (gamestate.lives, 0, 9), NULL, NULL), 110, 24);
    putnumber (&bar, gamestate.health, 144, 3);
    putnumber (&bar, ammo, 184, 3);
    for (int i = 0; i < 2; i++)
        if (gamestate.keys & 1 << i)
            mix (&bar, Burger_HudShape (0, H_KEYS + i, NULL, NULL), 216, 16 * i);
    draw (bar, (screenWidth - 320.0 * scaleFactor) / 2, screenHeight - StatusHeight (), StatusHeight () / 32.0, 320.0 * scaleFactor / 224 / (StatusHeight () / 32.0));
}

// The faces next to the difficulty on the Macintosh, returns false if there are none
bool Burger_DrawPortrait (int number, int x, int y)
{
    static bpicture_t faces[4];
    static bool tried;

    if (!MACGAME)
        return false;
    for (int i = 0; i < 4 && !tried; i++)
    {
        SDL_Color palette[256];
        byte nearest[256];

        memset (palette, 0, sizeof(palette));
        if (!Mac_Portrait (i, &faces[i], palette))
        {
            faces[i].width = 0;
            continue;
        }
        for (int j = 0; j < 256; j++)
            nearest[j] = color (palette[j].r, palette[j].g, palette[j].b);
        for (size_t j = 0; j < faces[i].pixels.size (); j++)
            faces[i].pixels[j] = nearest[faces[i].pixels[j]];
    }
    tried = true;
    if (faces[number].width == 0)
        return false;
    draw (faces[number], screenXofs + x * (double) scaleFactor, screenYofs + y * (double) scaleFactor, scaleFactor / 2.0);
    return true;
}

void Burger_DrawStatus (void)
{
    if ((viewsize == 21 && ingame) || bdata.episodes.empty ())
        return;
    if (SNESGAME)
    {
        drawsnesstatus ();
        return;
    }

    const bmapinfo_t &info = bdata.episodes[gamestate.episode].maps[gamestate.mapon];
    const int ammo = MACFULL && gamestate.weapon == wp_knife ? 0 : gamestate.weapon == wp_flamethrower ? bstate.gas : gamestate.weapon == wp_launcher ? bstate.missiles : gamestate.ammo;

    hudshape (H_BAR, 0, 160);
    hudnumber (info.scenario, 8, 176, 1);
    hudnumber (info.floor, 32, 176, 1);
    hudnumber (gamestate.score % 10000000, 56, 176, 7);
    hudnumber (bstate.treasure, 128, 176, 2);
    hudnumber (SDL_clamp (gamestate.lives, 0, 9), 188, 176, 1);
    hudnumber (gamestate.health, 210, 176, 3);
    hudnumber (ammo, 268, 176, 3);
    if (gamestate.keys & 1)
        hudshape (H_KEYS, 310, 164);
    if (gamestate.keys & 2)
        hudshape (H_KEYS + 1, 310, 184);
    hudshape (H_FACES + (gamestate.health > 0 ? bstate.faceframe : 9), 160, 164);
}

void Burger_UpdateFace (void)
{
    bstate.facecount -= tics;
    if (bstate.facecount > 0)
        return;

    const int base = gamestate.health <= BEATENUP ? 5 : 0, old = bstate.faceframe;
    if (SNESGAME)
    {
        // Between the two normal faces, in 1/15 of a second
        bstate.faceframe = ((old & 1) ^ 1) + base;
        bstate.facecount = ((US_RndT () & 31) + 1) * 4;
    }
    else
    {
        bstate.faceframe = old == base ? base + 1 : base;
        bstate.facecount = (US_RndT () & 31) + 4;
    }
    Burger_DrawStatus ();
}

// Into the 3D view, called while it is drawn
void Burger_DrawWeapon (void)
{
    double scale;
    int left, top;

    if (gamestate.weapon < wp_knife || gamestate.weapon > wp_launcher || playstate == ex_died)
        return;

    const int frame = gamestate.attackframe == 4 ? 1 : SDL_min (gamestate.attackframe, 3);
    const bpicture_t &shape = hud (H_WEAPONS + gamestate.weapon * 4 + frame, &scale, &left, &top);
    const int unit = MACGAME && scaleFactor > 1 ? 2 : 1;        // pixels of the shape in one of 320x160
    const double wider = SNESGAME ? WIDER : 1;
    // The view of the Macintosh is higher in the large window, the weapon is not
    const double size = (MACGAME ? ProjectionWidth () / 320.0 : SNESSCALE) / unit;

    draw (shape, viewscreenx + viewwidth / 2.0 + (left - 32 * unit) * size * wider, viewscreeny + viewheight - (64 * unit - top) * size, size, wider);
}

/*
=============================================================================

                                PICTURES OF THE MENUS

=============================================================================
*/

static void setpixel (byte *pic, int width, int x, int y, byte value)
{
    if (x >= 0 && x < width && y >= 0)
        pic[y * width + x] = value;
}

// A black plate with chrome letters, like the ones that the games show between the levels
static void maketitle (byte *pic, int width, int height, const char *text)
{
    int length = 0;

    memset (pic, menucolors.bord, width * height);
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++)
            if (y < height - 4)
            {
                const bool edge = y == 0 || x == 0 || x == width - 1 || y == height - 5;

                pic[y * width + x] = edge ? color (96, 96, 96) : color (0, 0, 31);
            }
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            setpixel (pic, width, i & 1 ? width - 5 + (j & 1) : 3 + (j & 1), i & 2 ? height - 10 + (j >> 1) : 3 + (j >> 1), color (130, 130, 130));

    for (const char *c = text; *c; c++)
        for (size_t i = 0; i < lengthof(titlefont); i++)
            if (titlefont[i].letter == *c)
                length += titlefont[i].width;

    int left = (width - length) / 2;
    const int top = (height - 4) / 2 - 14;
    for (const char *c = text; *c; c++)
        for (size_t i = 0; i < lengthof(titlefont); i++)
        {
            if (titlefont[i].letter != *c)
                continue;
            for (int y = 0; y < 28; y++)
                for (int x = 0; x < 32; x++)
                    if (titlefont[i].rows[y] >> (31 - x) & 1)
                    {
                        // Silver at the top, red at the bottom
                        const int shade = y < 13 ? 235 - (y - 3) * 9 : 0;

                        setpixel (pic, width, left + x + 1, top + y + 1, 0);
                        setpixel (pic, width, left + x, top + y,
                                  y < 13 ? color (shade, shade, shade) : color (230 - (y - 13) * 12, 24, 16));
                    }
            left += titlefont[i].width;
        }
}

static void maketext (byte *pic, int width, int height, const char *text, byte ink, byte paper, byte light, byte shadow)
{
    word w, h;
    const int oldfont = fontnumber;

    memset (pic, paper, width * height);
    for (int x = 0; x < width; x++)
    {
        pic[x] = light;
        pic[(height - 1) * width + x] = shadow;
    }
    for (int y = 0; y < height; y++)
    {
        pic[y * width] = light;
        pic[y * width + width - 1] = shadow;
    }
    fontnumber = 1;
    VW_MeasurePropString (text, &w, &h);
    const fontstruct *const font = VW_Font ();
    int left = (width - w) / 2;
    for (const char *c = text; *c; c++)
    {
        const byte ch = (byte) *c;

        for (int y = 0; y < h && y < height; y++)
            for (int x = 0; x < font->width[ch]; x++)
                if (((const byte *) font)[font->location[ch] + y * font->width[ch] + x])
                    setpixel (pic, width, left + x, y + (height - h) / 2 + 1, ink);
        left += font->width[ch];
    }
    fontnumber = oldfont;
}

// The sprite as a small picture, turned around if it looks to the left
static void makesprite (byte *pic, int width, int height, int number, bool turn, byte paper)
{
    const bpicture_t &sprite = bdata.sprites[number];
    int left = sprite.width, right = -1, top = sprite.height, bottom = -1;

    memset (pic, paper, width * height);
    for (int y = 0; y < sprite.height; y++)
        for (int x = 0; x < sprite.width; x++)
            if (sprite.mask[y * sprite.width + x] && y < sprite.height * 95 / 100)      // without the shadow
            {
                left = SDL_min (left, x);
                right = SDL_max (right, x);
                top = SDL_min (top, y);
                bottom = SDL_max (bottom, y);
            }
    if (right < left)
        return;

    const double scale = SDL_max ((right - left + 1.0) / width, (bottom - top + 1.0) / height);
    const int w = (int) ((right - left + 1) / scale), h = (int) ((bottom - top + 1) / scale);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            const int sx = left + (int) (((turn ? w - 1 - x : x) + 0.5) * scale), sy = top + (int) ((y + 0.5) * scale);
            const int source = SDL_min (sy, bottom) * sprite.width + SDL_min (sx, right);

            if (sprite.mask[source])
                setpixel (pic, width, x + (width - w) / 2, y + (height - h) / 2, sprite.pixels[source]);
        }
}

static void makelamp (byte *pic, int width, int height, bool on)
{
    memset (pic, menucolors.bkgd, width * height);
    for (int y = 0; y < 6; y++)
        for (int x = 2; x < 20; x++)
        {
            const bool edge = y == 0 || y == 5 || x == 2 || x == 19;

            setpixel (pic, width, x, y, edge ? color (70, 70, 70) : on ? color (255, 210, 40) : color (24, 24, 24));
        }
    if (on)
        for (int x = 5; x < 17; x++)
            setpixel (pic, width, x, 2, color (255, 255, 200));
}

// The bottom line: arrows, "MOVE", the key, "SELECT" and "ESC BACK". VWB_DrawFooter changes it for controllers.
static void makefooter (byte *pic, int width, int height)
{
    static const char *const rows[5] =          // # = a key, + = what it does
    {
        ".......#......+...+..++..+.+.+++......#....+++.+++.+...+++.+++.+++...###.###.###....++...+..+++.+.+...",
        "......###.....++.++.+..+.+.+.+......#.#....+...+...+...+...+....+....#...#...#......+.+.+.+.+...+.+...",
        "..............+.+.+.+..+.+.+.++....####....+++.++..+...++..+....+....##..###.#......++..+++.+...++....",
        "......###.....+...+.+..+.+.+.+......#........+.+...+...+...+....+....#.....#.#......+.+.+.+.+...+.+...",
        ".......#......+...+..++...+..+++...........+++.+++.+++.+++.+++..+....###.###.###....++..+.+.+++.+.+..."
    };
    const byte paper = color (8, 8, 16);

    memset (pic, menucolors.bord, width * height);
    for (int y = 8; y < 15; y++)
        for (int x = 4; x < width; x++)
            setpixel (pic, width, x, y, paper);
    for (int y = 0; y < 5; y++)
        for (int x = 0; rows[y][x]; x++)
            if (rows[y][x] != '.')
                setpixel (pic, width, x, 9 + y, rows[y][x] == '#' ? color (255, 255, 255) : color (220, 80, 48));
}

static byte *newpicture (int chunk, int width, int height)
{
    pictable[chunk - STARTPICS].width = (int16_t) width;
    pictable[chunk - STARTPICS].height = (int16_t) height;
    grsegs[chunk] = (byte *) calloc (1, width * height + 4);
    CHECKMALLOCRESULT(grsegs[chunk]);
    return grsegs[chunk];
}

bool Burger_HasChunk (int chunk)
{
    static const short made[] =
    {
        C_OPTIONSPIC, C_CONTROLPIC, C_CUSTOMIZEPIC, C_LOADGAMEPIC, C_SAVEGAMEPIC, C_HOWTOUGHPIC, HIGHSCORESPIC, C_CURSOR1PIC, C_CURSOR2PIC,
        C_SELECTEDPIC, C_NOTSELECTEDPIC, C_MOUSELBACKPIC, C_FXTITLEPIC,
        C_DIGITITLEPIC, C_MUSICTITLEPIC, C_DISKLOADING1PIC, C_DISKLOADING2PIC, C_NAMEPIC, C_LEVELPIC, C_SCOREPIC
    };

    if (chunk < STARTPICS || chunk == STARTTILE8)
        return true;
    for (size_t i = 0; i < lengthof(made); i++)
        if (made[i] == chunk)
            return true;
    return false;
}

// Makes the pictures that the menus load from the graphics file on the PC
void Burger_MakeChunk (int chunk)
{
    static const struct { int chunk, width, height; const char *title; } titles[] =
    {
        { C_OPTIONSPIC, 152, 48, "Options" }, { C_CONTROLPIC, 160, 48, "Control" }, { C_CUSTOMIZEPIC, 160, 48, "Customize" },
        { C_LOADGAMEPIC, 216, 48, "Load Game" }, { C_SAVEGAMEPIC, 216, 48, "Save Game" },
        { C_HOWTOUGHPIC, 216, 48, "New Game" }, { HIGHSCORESPIC, 224, 56, "High Scores" }
    };
    int width = 0, height = 0;
    byte *pic = NULL;

    if (grsegs[chunk])
        return;
    if (chunk == STARTFONT || chunk == STARTFONT + 1)
    {
        grsegs[chunk] = (byte *) calloc (1, 16);        // see pc98fonts
        return;
    }
    if (chunk >= STARTTILE8 && chunk < STARTTILE8 + 1)
    {
        grsegs[chunk] = (byte *) calloc (NUMTILE8, 64);
        return;
    }

    for (size_t i = 0; i < lengthof(titles); i++)
        if (titles[i].chunk == chunk)
        {
            pic = newpicture (chunk, width = titles[i].width, height = titles[i].height);
            maketitle (pic, width, height, titles[i].title);
        }
    switch (chunk)
    {
        case C_CURSOR1PIC:
        case C_CURSOR2PIC:
            pic = newpicture (chunk, width = 24, height = 16);
            makesprite (pic, width, height, B_MACHINEGUN, true, menucolors.bkgd);
            if (chunk == C_CURSOR2PIC)
                // It shoots for a moment
                for (int i = 0; i < 9; i++)
                    setpixel (pic, width, 21 + i % 3, 5 + i / 3, color (255, i % 2 ? 160 : 230, 40));
            break;
        case C_SELECTEDPIC:
        case C_NOTSELECTEDPIC:
            pic = newpicture (chunk, width = 24, height = 8);
            makelamp (pic, width, height, chunk == C_SELECTEDPIC);
            break;
        case C_MOUSELBACKPIC:
            pic = newpicture (chunk, width = 104, height = 16);
            makefooter (pic, width, height);
            break;
        case C_FXTITLEPIC:
        case C_DIGITITLEPIC:
        case C_MUSICTITLEPIC:
            pic = newpicture (chunk, width = 136, height = 16);
            maketext (pic, width, height, chunk == C_MUSICTITLEPIC ? "Music" : "Sound Effects", 0, color (190, 190, 190),
                      color (240, 240, 240), color (90, 90, 90));
            break;
        case C_DISKLOADING1PIC:
        case C_DISKLOADING2PIC:
            pic = newpicture (chunk, width = 32, height = 32);
            memset (pic, menucolors.box, width * height);
            for (int y = 0; y < 32; y++)
                for (int x = 0; x < 32; x++)
                {
                    const double dx = x - 15.5, dy = y - 15.5, r = sqrt (dx * dx + dy * dy);
                    const double angle = atan2 (dy, dx) + (chunk == C_DISKLOADING2PIC ? M_PI / 8 : 0);

                    if (r < 14.5)
                        pic[y * 32 + x] = r > 12.5 || r < 3.5 || (r > 5 && cos (angle * 4) > 0) ? color (50, 50, 50) : color (150, 150, 150);
                }
            break;
        case C_NAMEPIC:
        case C_LEVELPIC:
        case C_SCOREPIC:
            pic = newpicture (chunk, width = 48, height = 8);
            memset (pic, menucolors.bord, width * height);
            {
                static const char *const words[3] = { "Name", "Level", "Score" };
                const char *const text = words[chunk == C_NAMEPIC ? 0 : chunk == C_LEVELPIC ? 1 : 2];
                const fontstruct *const font = pc98fonts[SMALLFONT];
                int left = 0;

                // Above the names on the left, the levels in the middle and the scores on the right
                for (const char *c = text; *c; c++)
                    left += font->width[(byte) *c];
                left = chunk == C_NAMEPIC ? 4 : chunk == C_LEVELPIC ? (width - left) / 2 : width - 4 - left;
                for (const char *c = text; *c; c++)
                {
                    const byte ch = (byte) *c;
                    for (int y = 0; y < 8; y++)
                        for (int x = 0; x < font->width[ch]; x++)
                            if (((const byte *) font)[font->location[ch] + y * font->width[ch] + x])
                                setpixel (pic, width, left + x, y, menucolors.readh);
                    left += font->width[ch];
                }
            }
            break;
    }
    if (pic)
        VL_MungePic (pic, width, height);
}

extern byte bordercol;

void Burger_SetupHud (void)
{
    pc98fonts[0] = pc98fonts[SMALLFONT] = MakeFont (plainsmall, 10);
    pc98fonts[1] = MakeFont (boldbig, 13, 1);

    if (MACGAME)
    {
        // White windows on a gray desktop
        menucolors.bord = color (128, 128, 144);
        menucolors.bord2 = color (40, 40, 40);
        menucolors.deactive = color (176, 176, 176);
        menucolors.bkgd = color (238, 238, 238);
        menucolors.stripe = color (60, 60, 60);
        menucolors.read = color (60, 60, 60);
        menucolors.readh = color (24, 24, 160);
        menucolors.text = color (32, 32, 32);
        menucolors.highlight = color (200, 0, 0);
        menucolors.box = color (221, 221, 221);
        menucolors.headline = color (255, 255, 255);
    }
    else
    {
        // The dark blue of the cartridge
        menucolors.bord = color (0, 0, 96);
        menucolors.bord2 = color (64, 64, 200);
        menucolors.deactive = color (72, 72, 140);
        menucolors.bkgd = color (0, 0, 56);
        menucolors.stripe = color (64, 64, 200);
        menucolors.read = color (200, 160, 40);
        menucolors.readh = color (255, 224, 64);
        menucolors.text = color (160, 160, 176);
        menucolors.highlight = color (255, 255, 255);
        menucolors.box = color (176, 176, 176);
        menucolors.headline = color (255, 224, 64);
    }
    bordercol = menucolors.view = MACGAME ? color (72, 72, 80) : color (0, 0, 72);
    for (int i = 0; i < 3; i++)
        menucolors.shade[i] = MACGAME ? color (100 + 25 * i, 100 + 25 * i, 110 + 25 * i) : color (20 * i, 20 * i, 110 + 35 * i);
}

/*
=============================================================================

                                SCREENS

=============================================================================
*/

// Shows a full picture with its palette, returns true if a key was pressed. No time = waits for it.
static bool showpicture (int number, int palette, int time)
{
    SDL_Color colors[256];
    const bpicture_t picture = Burger_Picture (number);

    if (picture.width == 0)
        return false;
    if (!screenfaded)
        VW_FadeOut ();                          // it has other colors than the game
    newcanvas (picture.width, picture.height, 0);
    paste (picture, 0, 0);
    Burger_Palette (palette, colors);
    present ();
    VL_FadeIn (0, 255, colors, 30);
    if (time)
        return IN_UserInput (time) != 0;
    IN_Ack ();
    return true;
}

// The pictures of the Macintosh before the menu. Every key goes on to the next one, B on the logo of id shows
// Rebecca "Burger" Heineman and Brian Fargo as the artists of the game saw them.
static void mactitle (void)
{
    for (;;)
    {
        SDL_Color colors[256];
        int secret = 0;

        showpicture (P_MACPLAY, P_MACPLAY + 1, TickBase * 4);
        if (!screenfaded)
        {
            // With another palette the same pixels are the logo of id
            Burger_Palette (P_MACPLAY + 2, colors);
            VL_FadeIn (0, 255, colors, 60);
            const Uint64 end = SDL_GetTicks () + 4000;
            IN_StartAck ();
            while (SDL_GetTicks () < end)
            {
                IN_ProcessEvents ();
                if (LastScan == sc_B || IN_JoyButtons () & 1 << 1)
                    secret = 1;
                if (IN_CheckAck ())
                    break;
                VL_Delay (5);
            }
        }
        if (secret)
            showpicture (P_BURGER, P_BURGER + 1, TickBase * 10);
        // The first game waits for a key, the full one starts again
        if (showpicture (P_TITLE, P_TITLE + 1, MACFULL ? TickBase * 6 : 0))
            break;
    }
    VW_FadeOut ();
}

// The pictures before the menu. Returns true if the player wants to go on.
bool Burger_Title (void)
{
    if (SNESGAME)
        return Snes_Title ();
    mactitle ();
    return true;
}

void Burger_GetPsyched (void)
{
    const bpicture_t picture = Burger_Picture (P_PSYCHED);
    const double scale = scaleFactor, left = screenWidth / 2.0 - picture.width * scale / 2, top = screenYofs + 52 * scale;

    VW_FadeOut ();
    VL_BarScaledCoord (0, 0, screenWidth, screenHeight - (viewsize == 21 ? 0 : StatusHeight ()), 0);
    Burger_DrawStatus ();
    draw (picture, left, top, scale);
    VW_UpdateScreen ();
    VW_FadeIn ();
    for (int i = 0; i <= 184; i += 8)
    {
        VL_BarScaledCoord ((int) (left + 20 * scale), (int) (top + 46 * scale), (int) (i * scale), (int) (4 * scale), color (220, 0, 0));
        VW_UpdateScreen ();
        VL_Delay (12);
    }
    VL_Delay (200);
}

void Burger_DrawPaused (void)
{
    const bpicture_t picture = Burger_Picture (P_PAUSED);
    const double scale = SDL_min ((double) scaleFactor, viewwidth / 240.0);

    draw (picture, viewscreenx + (viewwidth - picture.width * scale) / 2, viewscreeny + (viewheight - picture.height * scale) / 2, scale);
}

static int shownplayer;
static Uint64 playertime;

// Only on the Macintosh, with zeros in front like in the status bar
static void bonusnumber (int number, int left, int top, int digits)
{
    char text[16];

    snprintf (text, sizeof(text), "%0*d", digits, SDL_clamp (number, 0, 9999999));
    for (int i = 0; text[i]; i++)
        paste (Burger_HudShape (1, H_BONUSDIGITS + text[i] - '0', NULL, NULL), left + 12 * i, top);
}

static bool breathe (int time)
{
    const Uint64 end = SDL_GetTicks () + time * 1000 / 60;

    do
    {
        if (SDL_GetTicks () - playertime > 330)
        {
            playertime = SDL_GetTicks ();
            if (shownplayer != 2)
                shownplayer ^= 1;
            if (MACGAME)
                paste (Mac_Player (shownplayer), 73, 48);
            present ();
        }
        VL_Delay (5);
        if (IN_CheckAck ())
        {
            IN_StartAck ();                     // every step has to be skipped on its own
            return true;
        }
    } while (SDL_GetTicks () < end);
    return false;
}

static void click (int number)
{
    SD_PlaySound ((soundnames) (BURGERSOUND + number));
}

// The floor is done: time, treasure, enemies and secrets
void Burger_LevelCompleted (void)
{
    enum { BOXX = 353, BONUSY = 103, TIMEY = 140, PARY = 180, RATIOY = 217, SCOREY = 332 };
    static const int ratioy[3] = { RATIOY, RATIOY + 36, RATIOY + 74 };
    const int par = bdata.episodes[gamestate.episode].maps[gamestate.mapon].par;
    const int time = SDL_min (gamestate.TimeCount / TickBase, 99 * 60 + 59);
    const int counts[3][2] =
    {
        { gamestate.treasurecount, gamestate.treasuretotal }, { gamestate.killcount, gamestate.killtotal },
        { gamestate.secretcount, gamestate.secrettotal }
    };
    SDL_Color colors[256];
    int ratios[3], bonus = 0;

    ClearSplitVWB ();
    StartCPMusic (ENDLEVEL_MUS);
    IN_ClearKeysDown ();
    IN_StartAck ();
    shownplayer = 0;
    playertime = 0;

    for (int i = 0; i < 3; i++)
        ratios[i] = counts[i][1] ? SDL_min (counts[i][0] * 100 / counts[i][1], 100) : 100;
    if (!MACGAME)
    {
        Snes_LevelCompleted (ratios, time, par, Burger_LevelAfter ());
        return;
    }

    newcanvas (512, 384, 0);
    paste (Burger_Picture (P_INTERMISSION), 0, 0);
    Burger_Palette (P_INTERMISSION + 1, colors);
    paste (Mac_Player (0), 73, 48);
    bonusnumber (gamestate.score, BOXX, SCOREY, 7);
    present ();
    VL_FadeIn (0, 255, colors, 1);
    breathe (60);

    bonusnumber (time / 60, BOXX, TIMEY, 2);
    bonusnumber (time % 60, BOXX + 36, TIMEY, 2);
    bonusnumber (par / 60, BOXX, PARY, 2);
    bonusnumber (par % 60, BOXX + 36, PARY, 2);
    if (time < par)
    {
        bonus = (par - time) * 50;
        bonusnumber (bonus, BOXX, BONUSY, 7);
        present ();
        click (BS_EXTRA);
        breathe (60);
    }
    present ();

    for (int i = 0; i < 3; i++)
    {
        bool skip = false;

        for (int j = 0; j < ratios[i] && !skip; j += 10)
        {
            bonusnumber (j, BOXX, ratioy[i], 3);
            present ();
            click (BS_MACHINEGUN);
            skip = breathe (6);
        }
        bonusnumber (ratios[i], BOXX, ratioy[i], 3);
        present ();
        if (ratios[i] < 100)
            continue;
        if (!skip)
        {
            click (BS_EXTRA);
            VL_Delay (500);
        }
        bonus += 10000;
        bonusnumber (bonus, BOXX, BONUSY, 7);
        present ();
        if (!skip)
            breathe (60);
    }

    if (bonus > 0)
    {
        while (bonus > 0)
        {
            const int part = SDL_min (bonus, 1000);

            bonus -= part;
            Burger_GivePoints (part);
            bonusnumber (gamestate.score, BOXX, SCOREY, 7);
            bonusnumber (bonus, BOXX, BONUSY, 7);
            present ();
            click (BS_MACHINEGUN);
            if (breathe (6))
            {
                Burger_GivePoints (bonus);
                bonus = 0;
                bonusnumber (gamestate.score, BOXX, SCOREY, 7);
                bonusnumber (bonus, BOXX, BONUSY, 7);
                present ();
            }
        }
        breathe (60);
    }
    if (ratios[0] + ratios[1] + ratios[2] == 300)
    {
        shownplayer = 2;
        playertime = 0;
        click (BS_THUMBSUP);
    }
    IN_StartAck ();
    while (!breathe (60))
        ;
    VW_FadeOut ();
}

// The first game ends with a window that says how to get the next one. The full game has no such window.
void Burger_Farewell (void)
{
    enum { WIDTH = 494, HEIGHT = 350, LEFT = (512 - WIDTH) / 2, TOP = (384 - HEIGHT) / 2 };
    static const struct { int x, y, width, height; } button = { 213, 313, 71, 23 };
    std::vector<mactext_t> lines;
    SDL_Color palette[256];
    bpicture_t icon;

    if (!MACGAME || MACFULL || !Mac_Farewell (&lines, &icon, palette))
        return;

    const byte black = 0, white = color (255, 255, 255), gray = color (170, 170, 170);
    newcanvas (512, 384, black);
    const auto box = [] (int left, int top, int width, int height, byte fill)
    {
        for (int y = top; y < top + height; y++)
            memset (&canvas[y * canvaswidth + left], fill, width);
    };
    // The window has the two lines of the system around it
    box (LEFT - 7, TOP - 7, WIDTH + 14, HEIGHT + 14, white);
    box (LEFT - 6, TOP - 6, WIDTH + 12, HEIGHT + 12, gray);
    box (LEFT - 5, TOP - 5, WIDTH + 10, HEIGHT + 10, white);
    box (LEFT - 3, TOP - 3, WIDTH + 6, HEIGHT + 6, black);
    box (LEFT - 1, TOP - 1, WIDTH + 2, HEIGHT + 2, white);
    for (size_t i = 0; i < icon.pixels.size (); i++)
        icon.pixels[i] = color (palette[icon.pixels[i]].r, palette[icon.pixels[i]].g, palette[icon.pixels[i]].b);
    paste (icon, LEFT + 16, TOP + 16);
    for (int ring = 0; ring < 2; ring++)
    {
        // The button and the thick frame of the one for the Enter key
        const int grow = ring ? 4 : 0, thick = ring ? 3 : 1, round = ring ? 8 : 5;
        const int left = LEFT + button.x - grow, top = TOP + button.y - grow, width = button.width + 2 * grow, height = button.height + 2 * grow;

        for (int y = 0; y < height; y++)
            for (int x = 0; x < width; x++)
            {
                const int dx = SDL_max (round - SDL_min (x, width - 1 - x), 0), dy = SDL_max (round - SDL_min (y, height - 1 - y), 0);
                const int edge = dx && dy ? round - (int) lround (sqrt ((double) (dx * dx + dy * dy)))
                                          : SDL_min (SDL_min (x, width - 1 - x), SDL_min (y, height - 1 - y));

                if (edge >= 0 && edge < thick)
                    canvas[(top + y) * canvaswidth + left + x] = black;
            }
    }

    lines.push_back ({ button.x + 28, button.y + 15, true, "OK" });
    for (size_t i = 0; i < lines.size (); i++)
    {
        const fontstruct *const font = pc98fonts[SMALLFONT];
        int left = LEFT + lines[i].x;
        bool bold = lines[i].bold;

        for (const char *c = lines[i].text.c_str (); *c; c++)
        {
            const byte ch = (byte) *c;

            if (ch == '\1')
            {
                bold = !bold;           // around the words that are bold inside of a line
                continue;
            }
            for (int y = 0; y < font->height; y++)
                for (int x = 0; x < font->width[ch]; x++)
                    for (int twice = 0; twice <= bold; twice++)
                    {
                        const int dx = left + x + twice, dy = TOP + lines[i].y - 8 + y;

                        if (((const byte *) font)[font->location[ch] + y * font->width[ch] + x] && dx < canvaswidth && dy >= 0 && dy < canvasheight)
                            canvas[dy * canvaswidth + dx] = black;
                    }
            left += font->width[ch] + bold;
        }
    }
    present ();
    VW_FadeIn ();
    IN_ClearKeysDown ();
    IN_Ack ();
    VW_FadeOut ();
    IN_ClearKeysDown ();
}

// "Game Over" or "Victory!" comes closer and pulses until a key is pressed.
static void waitvbl (int count)
{
    static Uint64 last;
    const Uint64 wait = (Uint64) count * SDL_NS_PER_SECOND / 60, now = SDL_GetTicksNS ();

    if (now - last < wait)
        SDL_DelayNS (wait - (now - last));
    last = SDL_GetTicksNS ();
}

// The view turns to the one who did it. On the Super Nintendo it becomes red first.
void Burger_DeathScene (void)
{
    const double from = player->angle;
    double to = from;

    gamestate.attackframe = 0;
    gamestate.weapon = (weapontype) -1;
    SD_PlaySound (PLAYERDEATHSND);
    bstate.faceframe = 9;
    Burger_DrawStatus ();
    if (killerobj)
        to = atan2 ((double) (player->y - killerobj->y), (double) (killerobj->x - player->x)) * 180 / M_PI;
    double turn = fmod (to - from + 720, 360);
    if (turn > 180)
        turn -= 360;

    if (SNESGAME || port_macflashes)
        for (int red = Snes_Red (); red < 64; red += 2)
        {
            Snes_Tint (0, red >> 1);
            ThreeDRefresh ();
            waitvbl (1);
        }
    const int frames = SNESGAME ? (int) (fabs (turn) * 60 / 84.375 + 0.5) : turn != 0 ? 30 : 0;
    for (int i = 1; i <= frames; i++)
    {
        const double angle = fmod (from + turn * i / frames + 720, 360);

        player->angle = (short) angle;
        smoothangle = (float) (angle - player->angle);
        ThreeDRefresh ();
        waitvbl (1);
    }
    smoothangle = 0;
    ThreeDRefresh ();
    gamestate.weapon = wp_pistol;
    IN_ClearKeysDown ();
    if (gamestate.lives > 0)
    {
        IN_Ack ();
        VW_FadeOut ();
    }
}

void Burger_Ending (bool won)
{
    // The size of the words is for the 160 lines of the original, they come closer and then move a bit.
    const bool large = won || SNESGAME;
    const int low = large ? 200 : 100, high = large ? 240 : 120, slow = large ? 4 : 2;
    int size = large ? 16 : 8, step = size;

    IN_ClearKeysDown ();
    IN_StartAck ();
    bstate.over = won ? B_VICTORY : B_GAMEOVER;
    do
    {
        // The size is for the 160 lines of the original
        bstate.oversize = size;
        ThreeDRefresh ();
        waitvbl (SNESGAME ? 6 : step > slow ? 2 : 1);
        size += step;
        if (size >= high)
            step = -slow;
        else if (size <= low && step < 0)
            step = slow;
    } while (!IN_CheckAck ());
    bstate.over = 0;
    IN_ClearKeysDown ();
}

// Drawn over the enemy before the picture gets on the screen
static bpicture_t casttext;

void Burger_DrawCastText (void)
{
    const double scale = viewheight / 160.0;

    if (casttext.width > 0)
        draw (casttext, viewscreenx, viewscreeny, scale, viewwidth / (224 * scale));
}

// A line at the top of the view, below the counter
void Burger_DrawMessage (const char *text)
{
    static std::string shown;
    static bpicture_t picture;
    const double scale = SNESSCALE;

    if (shown != text)
    {
        shown = text;
        picture = Snes_MessageText (text);
    }
    draw (picture, viewscreenx + (viewwidth - 224 * scale * WIDER) / 2, viewscreeny + 14 * scale, scale, WIDER);
}

// The enemies walk on the spot, each one for five seconds. Left and right show another one. In the beta they only
// change with these keys.
void Burger_Cast (const std::vector<std::string> &names, const char *title, bool beta)
{
    enum { FOES = 12, STEPS = 60 };
    int cycle = 0, faded = true;
    bool released = false;

    IN_ClearKeysDown ();
    for (int foe = 0; foe < FOES;)
    {
        casttext = Snes_CastText (title, foe < (int) names.size () ? names[foe].c_str () : "");
        int frame = 0, tics = 1, length;

        for (;;)
        {
            if (!beta && ++cycle > STEPS)
            {
                cycle = 0;
                foe = (foe + 1) % FOES;
                break;
            }
            if (!--tics)
            {
                Burger_WalkShape (foe, ++frame, &length);
                tics = SDL_max (length, 1);
            }
            bstate.over = Burger_WalkShape (foe, frame, &length);
            bstate.oversize = 128;
            ThreeDRefresh ();
            if (faded)
            {
                VW_FadeIn ();
                faded = false;
            }
            waitvbl (beta ? 6 : 5);

            const int button = Snes_CastButton ();
            if (!button)
                released = true;
            if (!button || !released)
                continue;
            released = false;
            if (button == 2)
            {
                foe = FOES;
                break;
            }
            if (foe + button >= 0 && foe + button < FOES)
            {
                foe += button;
                break;
            }
        }
    }
    casttext = bpicture_t ();
    bstate.over = 0;
    IN_ClearKeysDown ();
}
