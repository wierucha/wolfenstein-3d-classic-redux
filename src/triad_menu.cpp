// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Title and menus of the November 1993 prototype of Rise of the Triad. See triad.h.
//
// Everything is drawn to a picture of 320x200 first and then shown in the size of the screen.

#include "wl_def.h"
#include "port.h"
#include "triad.h"

static byte page[200][320];
static const byte *smallfont, *bigfont, *background;
static byte darker[256], brighter[256];     // colors for shadows and edges

static void showpage (void)
{
    byte *const vbuf = VL_LockSurface(screenBuffer);

    if (vbuf == NULL)
        return;
    memset(vbuf, 0, bufferPitch * screenHeight);
    for (unsigned y = 0; y < 200 * scaleFactor; y++)
    {
        byte *dest = vbuf + y * bufferPitch + screenXofs;
        const byte *const line = page[y / scaleFactor];

        for (int x = 0; x < 320; x++, dest += scaleFactor)
            memset(dest, line[x], scaleFactor);
    }
    VL_UnlockSurface(screenBuffer);
    VW_UpdateScreen();
}

// The original calculates brightness and color difference in bytes, with all of their overflows.
static void makeshadows (void)
{
    static const int toyiq[9] = { 299, 587, 114, 596, -275, -321, 212, -528, 311 };
    static const int torgb[9] = { 1003089, 954849, 617860, 996776, -270706, -644788, 1008498, -1110485, 1699568 };
    int size, tablesize;
    const byte *const palette = Triad_Data(Triad_Lump("PAL"), &size);
    byte *const nearest = Triad_ReadFile("NEWTABLE.DAT", &tablesize);

    if (tablesize < 0x8000)
        Quit("NEWTABLE.DAT is damaged.");

    for (int color = 0; color < 256; color++)
        for (int kind = 0; kind < 2; kind++)
        {
            byte yiq[3], rgb[3];

            for (int i = 0; i < 3; i++)
            {
                yiq[i] = 0;
                for (int j = 0; j < 3; j++)
                    yiq[i] += (byte) (toyiq[3 * i + j] * palette[3 * color + j] / 1000);
            }
            yiq[0] = (byte) (kind ? yiq[0] + (yiq[0] >> 2) : yiq[0] - (yiq[0] >> 2));
            for (int i = 0; i < 3; i++)
            {
                rgb[i] = 0;
                for (int j = 0; j < 3; j++)
                    rgb[i] += (byte) (torgb[3 * i + j] * yiq[j] / 1000000);
            }
            (kind ? brighter : darker)[color] = nearest[(rgb[0] >> 3) << 10 | (rgb[1] >> 3) << 5 | rgb[2] >> 3];
        }
    free(nearest);
}

static int read16 (const byte *data)
{
    return (int16_t) (data[0] | data[1] << 8);
}

static void drawpic (const char *name, int left, int top, bool shadow)
{
    int size;
    const byte *const data = Triad_Data(Triad_Lump(name), &size);
    if (data == NULL || size < 8)
        return;

    const int width = read16(data), topoffset = read16(data + 6);
    if (width <= 0 || size < 8 + 2 * width)
        return;

    for (int x = 0; x < width; x++)
        for (int pos = (word) read16(data + 8 + 2 * x); pos + 2 <= size && data[pos] != 0xff; )
        {
            const int start = data[pos] - topoffset, length = data[pos + 1];

            pos += 2;
            if (pos + length > size)
                return;
            for (int i = 0; i < length; i++)
                if (left + x >= 0 && left + x < 320 && top + start + i >= 0 && top + start + i < 200)
                {
                    byte &pixel = page[top + start + i][left + x];
                    pixel = shadow ? darker[pixel] : data[pos + i];
                }
            pos += length;
        }
}

static int drawtext (const byte *font, const char *text, int left, int top, bool shadow)
{
    const int height = read16(font);

    for (; *text; text++)
    {
        const int c = (byte) *text;
        const byte *source = font + read16(font + 2 * (c + 0x62));

        for (int width = font[c - 0x1d]; width > 0; width--, left++)
            for (int y = 0; y < height; y++, source++)
                if (*source && left >= 0 && left < 320 && top + y < 200)
                {
                    byte &pixel = page[top + y][left];
                    pixel = shadow ? darker[pixel] : *source;
                }
    }
    return left;
}

static void changeline (int left, int top, int width, int height, const byte *colors)
{
    for (int y = top; y < top + height; y++)
        for (int x = left; x < left + width; x++)
            if (x >= 0 && x < 320 && y >= 0 && y < 200)
                page[y][x] = colors[page[y][x]];
}

// Pressed into the background
static void drawedge (int left, int top, int width, int height)
{
    changeline(left, top, width + 1, 1, darker);
    changeline(left, top + 1, 1, height - 1, darker);
    changeline(left, top + height, width + 1, 1, brighter);
    changeline(left + width, top + 1, 1, height - 1, brighter);
}

static void drawbox (int left, int top, int width, int height)
{
    changeline(left, top, width + 1, 1, darker);
    changeline(left + 1, top + 1, width - 1, 1, brighter);
    changeline(left, top + 1, 1, height - 1, darker);
    changeline(left + 1, top + 2, 1, height - 3, brighter);
    changeline(left, top + height, width + 1, 1, brighter);
    changeline(left + 1, top + height - 1, width - 1, 1, darker);
    changeline(left + width, top + 1, 1, height - 1, brighter);
    changeline(left + width - 1, top + 2, 1, height - 3, darker);
}

// The four planes of the VGA one after the other
static void drawbackground (int left, int top, int width, int height)
{
    for (int y = top; y < top + height; y++)
        for (int x = left; x < left + width; x++)
            page[y][x] = background[2 + (x & 3) * 16000 + y * 80 + (x >> 2)];
}

void Triad_WaitRelease (void)
{
    ControlInfo ci;

    do
    {
        VL_Delay(5);
        IN_ProcessEvents();
        ReadAnyControl(&ci);
    } while (ci.button0 || ci.button1 || ci.button2 || ci.button3 || Keyboard[sc_Escape] || Keyboard[sc_Enter]
             || Keyboard[sc_Space] || Keyboard[sc_BackSpace] || Keyboard[sc_Tab] || IN_JoyButtons());
    IN_ClearKeysDown();
}

void Triad_Quit (void)
{
    IN_Shutdown();
    VL_Shutdown();
    SDL_Quit();
    exit(0);
}

/*
=============================================================================

                                TITLE

=============================================================================
*/

// Reads a picture of Deluxe Paint. Returns false if it is damaged.
static bool readlbm (const char *name, byte *dest, SDL_Color *palette)
{
    int size;
    byte *const file = Triad_ReadFile(name, &size);
    bool ok = false;

    if (size >= 12 && !memcmp(file, "FORM", 4) && !memcmp(file + 8, "PBM ", 4))
        for (int pos = 12; pos + 8 <= size; )
        {
            const byte *const chunk = file + pos + 8;
            const Uint32 length = (Uint32) file[pos + 4] << 24 | file[pos + 5] << 16 | file[pos + 6] << 8 | file[pos + 7];

            if (length > (Uint32) (size - pos - 8))
                break;
            if (!memcmp(file + pos, "BMHD", 4) && (length < 20 || chunk[0] != 1 || chunk[1] != 0x40 || chunk[3] != 200))
                break;                  // not 320x200
            if (!memcmp(file + pos, "CMAP", 4) && length >= 768)
                for (int i = 0; i < 256; i++)
                {
                    palette[i].r = (chunk[3 * i] >> 2) * 255 / 63;
                    palette[i].g = (chunk[3 * i + 1] >> 2) * 255 / 63;
                    palette[i].b = (chunk[3 * i + 2] >> 2) * 255 / 63;
                    palette[i].a = 255;
                }
            if (!memcmp(file + pos, "BODY", 4))
            {
                int filled = 0;

                for (Uint32 i = 0; i < length && filled < 64000; )
                {
                    const int count = (signed char) chunk[i++];

                    if (count >= 0)
                        for (int j = 0; j <= count && i < length && filled < 64000; j++)
                            dest[filled++] = chunk[i++];
                    else if (count > -128 && i < length)
                    {
                        for (int j = 0; j <= -count && filled < 64000; j++)
                            dest[filled++] = chunk[i];
                        i++;
                    }
                }
                ok = filled == 64000;
            }
            pos += 8 + length + (length & 1);
        }
    free(file);
    return ok;
}

static bool anykey (void)
{
    ControlInfo ci;

    IN_ProcessEvents();
    ReadAnyControl(&ci);
    return LastScan != sc_None || ci.button0 || ci.button1 || ci.button2 || ci.button3 || IN_JoyButtons();
}

// Title and credits in turns until a key is pressed. A table has the colors between any two colors.
void Triad_Title (void)
{
    enum { FADESTEPS = 4 };
    static byte pictures[2][64000];
    SDL_Color palette[256];
    int size;

    memset(palette, 0, sizeof(palette));
    if (!readlbm("CREDITS.LBM", pictures[1], palette) || !readlbm("TITLE.LBM", pictures[0], palette))
        return;

    byte *const mix = Triad_ReadFile("FTABLES4.DAT", &size);

    VL_SetPalette(palette, true);
    IN_ClearKeysDown();
    for (int which = 0; ; which = !which)
    {
        memcpy(page, pictures[which], sizeof(page));
        showpage();
        for (const Uint64 end = SDL_GetTicks() + 400 * 1000 / 70; SDL_GetTicks() < end; VL_Delay(5))
            if (anykey())
                goto done;

        for (int i = 0; i < FADESTEPS && size >= FADESTEPS * 0x10000; i++)
        {
            for (int j = 0; j < 64000; j++)
                page[j / 320][j % 320] = mix[i * 0x10000 + pictures[which][j] * 256 + pictures[!which][j]];
            showpage();
            VL_Delay(60);
        }
    }
done:
    free(mix);
    memset(page, 0, sizeof(page));
    Triad_WaitRelease();
}

/*
=============================================================================

                                MENUS

=============================================================================
*/

struct item_t { bool active; const char *pic; ScanCode key; };

enum { M_NEWGAME, M_SOUND, M_CONTROL, M_LOAD, M_SAVE, M_VIEW, M_READTHIS, M_SCORES, M_BACK, M_QUIT, NUMMAINITEMS };

static const item_t mainitems[NUMMAINITEMS] =
{
    { true, "MM_OPT1", sc_N }, { true, "MM_OPT2", sc_S }, { true, "MM_OPT3", sc_C }, { true, "MM_OPT4", sc_L },
    { true, "MM_OPT5", sc_G }, { true, "MM_OPT6", sc_V }, { true, "MM_OPT7", sc_R }, { true, "MM_OPT8", sc_H },
    { true, "MM_OPT9", sc_B }, { true, "MM_OPT10", sc_Q }
};

struct menu_t
{
    int left, top, count, indent;
    const item_t *items;
    void (*draw) (int current);         // everything but the cursor
};

static void drawitems (const menu_t &menu, int current)
{
    const int left = menu.left + menu.indent;

    for (int i = 0; i < menu.count; i++)
    {
        const int top = menu.top + 13 * i;

        if (menu.items[i].pic == NULL)
            continue;
        if (!menu.items[i].active)
            drawpic(menu.items[i].pic, left, top, true);
        else if (i == current)
        {
            drawpic(menu.items[i].pic, left, top + 1, true);
            drawpic(menu.items[i].pic, left - 2, top - 1, false);
        }
        else
            drawpic(menu.items[i].pic, left, top, false);
    }
}

static void drawcursor (const menu_t &menu, int top)
{
    char name[9];

    SDL_snprintf(name, sizeof(name), "CURSOR%d", (int) (SDL_GetTicks() / 100 % 8) + 1);
    drawpic(name, menu.left & ~7, menu.top - 2 + top, false);
}

static void drawmenu (const menu_t &menu, int current, int cursor)
{
    drawbackground(0, 0, 320, 200);
    menu.draw(current);
    drawcursor(menu, cursor);
    showpage();
}

// Returns the chosen item or -1
static int runmenu (const menu_t &menu, int &current)
{
    Uint64 repeat = 0;

    Triad_WaitRelease();
    while (1)
    {
        ControlInfo ci;
        int next = current;

        drawmenu(menu, current, 13 * current);
        VL_Delay(5);
        IN_ProcessEvents();
        ReadAnyControl(&ci);

        if (ci.button1 || Keyboard[sc_Escape])
            return -1;
        if (ci.button0 || Keyboard[sc_Enter] || Keyboard[sc_Space])
            return current;

        for (int i = 1; i < menu.count; i++)
        {
            const int item = (current + i) % menu.count;

            if (menu.items[item].active && menu.items[item].key != sc_None && Keyboard[menu.items[item].key])
            {
                next = item;
                break;
            }
        }
        if (ci.dir == dir_None)
            repeat = 0;
        else if ((ci.dir == dir_North || ci.dir == dir_South) && SDL_GetTicks() >= repeat)
        {
            const int step = ci.dir == dir_North ? menu.count - 1 : 1;

            repeat = SDL_GetTicks() + (repeat ? 140 : 300);
            do
                next = (next + step) % menu.count;
            while (!menu.items[next].active);
        }
        if (next != current)
        {
            if (abs(next - current) == 1)
            {
                drawmenu(menu, current, 13 * current + (next > current ? 6 : -6));
                VL_Delay(40);
            }
            current = next;
        }
    }
}

static const menu_t mainscreen =
{
    65, 54, NUMMAINITEMS, 22, mainitems, [](int current)
    {
        drawbox(0x39, 0x30, 0xc1, 0x8b);
        drawitems(mainscreen, current);
    }
};

static void drawlamp (int left, int top, bool on)
{
    drawpic(on ? "SND_ON" : "SND_OFF", left, top, false);
}

// The program has no sounds yet, the choices do nothing
static int soundchoices[3] = { 2, 7, 11 };

static const item_t sounditems[] =
{
    { true, "SND_NONE" }, { true, "SND_PC" }, { true, "SND_ADSB" }, { false, NULL }, { false, NULL },
    { true, "SND_NONE" }, { false, "SND_SS" }, { true, "SND_SB" }, { false, NULL }, { false, NULL },
    { true, "SND_NONE" }, { true, "SND_ADSB" }
};

static const menu_t soundscreen =
{
    48, 20, lengthof(sounditems), 52, sounditems, [](int current)
    {
        drawbox(0x28, 0x10, 0xfa, 0x2e);
        drawbox(0x28, 0x51, 0xfa, 0x2e);
        drawbox(0x28, 0x92, 0xfa, 0x21);
        drawitems(soundscreen, current);
        for (int i = 0; i < (int) lengthof(sounditems); i++)
            if (sounditems[i].pic != NULL)
                drawlamp(0x48, 13 * i + 0x16, i == soundchoices[i / 5]);
    }
};

// The choices do nothing yet
static void runemptymenu (const menu_t &menu)
{
    int which = 0;

    while (runmenu(menu, which) >= 0)
        ;
}

static void runsoundmenu (void)
{
    int which = 0;

    while (runmenu(soundscreen, which) >= 0)
        soundchoices[which / 5] = which;
}

static const item_t controlitems[] =
{
    { true, "CTL_MIC" }, { false, "CTL_JEN" }, { false, "CTL_JP2" }, { false, "CTL_GPD" }, { true, "CTL_MSE" },
    { true, "CTL_CUS" }
};

static const menu_t controlscreen =
{
    24, 70, lengthof(controlitems), 56, controlitems, [](int current)
    {
        drawbox(0x10, 0x41, 0x11c, 0x56);
        drawitems(controlscreen, current);
        for (int i = 0; i < 4; i++)
            drawlamp(56, 13 * i + 0x49, i == 0);
    }
};

static const item_t slots[] =
{
    { true }, { true }, { true }, { true }, { true }, { true }, { true }, { true }, { true }, { true }
};

static const menu_t slotscreen =
{
    85, 55, lengthof(slots), 24, slots, [](int)
    {
        drawbox(0x4b, 0x32, 0xaf, 0x8c);
        for (int i = 0; i < (int) lengthof(slots); i++)
        {
            drawedge(0x6d, 13 * i + 0x37, 0x88, 11);
            drawtext(smallfont, "      - empty -", 0x6f, 13 * i + 0x39, false);
        }
    }
};

// Change View did nothing yet, so there is room for the settings of the port.
static const struct { int scale; const char *name; } details[] =
{
    { 1, "Original" }, { 2, "Medium" }, { 4, "High" }, { 6, "Maximum" }
};

enum { V_DETAIL, V_FULLSCREEN, V_WIDESCREEN, V_SMOOTH, V_FLOORS, V_MODERN, V_BACKGROUND, NUMVIEWITEMS };

static const item_t viewitems[NUMVIEWITEMS] = { { true }, { true }, { true }, { true }, { true }, { true }, { true } };

static int currentdetail (void)
{
    int i = lengthof(details) - 1;

    while (i > 0 && details[i].scale > port_scale)
        i--;
    return i;
}

static const menu_t viewscreen =
{
    48, 64, NUMVIEWITEMS, 0, viewitems, [](int current)
    {
        static const char *const names[NUMVIEWITEMS] =
        {
            "Detail", "Fullscreen", "Widescreen", "Smooth motion", "Floors and ceilings", "Modern controls",
            "Controller always on"
        };
        const bool on[NUMVIEWITEMS] = { false, fullscreen != 0, port_widescreen != 0, port_smooth != 0, triadplanes,
            port_moderncontrols != 0, port_padbackground != 0 };

        drawbox(0x28, 0x38, 0xf0, 0x62);
        for (int i = 0; i < NUMVIEWITEMS; i++)
        {
            const int left = 100, top = 64 + 13 * i;
            char text[64];

            if (i == V_DETAIL)
                SDL_snprintf(text, sizeof(text), "%s: %s", names[i], details[currentdetail()].name);
            else
            {
                SDL_strlcpy(text, names[i], sizeof(text));
                drawlamp(0x48, top - 1, on[i]);
            }
            if (i == current)
            {
                drawtext(smallfont, text, left, top + 1, true);
                drawtext(smallfont, text, left - 2, top - 1, false);
            }
            else
                drawtext(smallfont, text, left, top, false);
        }
    }
};

static void runviewmenu (void)
{
    int which = 0;

    while (runmenu(viewscreen, which) >= 0)
        switch (which)
        {
            case V_DETAIL:
                port_scale = details[(currentdetail() + 1) % lengthof(details)].scale;
                VL_ChangeResolution(port_scale);
                Port_SaveSetting("scale", port_scale);
                break;
            case V_FULLSCREEN:
                IN_ToggleFullScreen();
                Port_SaveSetting("fullscreen", fullscreen);
                break;
            case V_WIDESCREEN:
                port_widescreen = !port_widescreen;
                VL_ChangeResolution(port_scale);
                Port_SaveSetting("widescreen", port_widescreen);
                break;
            case V_SMOOTH:
                port_smooth = !port_smooth;
                Port_SaveSetting("smooth", port_smooth);
                break;
            case V_FLOORS:
                triadplanes = !triadplanes;
                break;
            case V_MODERN:
                port_moderncontrols = !port_moderncontrols;
                Port_SaveSetting("moderncontrols", port_moderncontrols);
                break;
            case V_BACKGROUND:
                port_padbackground = !port_padbackground;
                IN_ApplyPadBackground();
                Port_SaveSetting("backgroundpad", port_padbackground);
                break;
        }
}

static void drawquit (bool yes)
{
    static const char *const names[2] = { "No", "Yes" };
    static const int lefts[2] = { 0xbf, 0x98 };

    drawbackground(0x57, 0x59, 0x92, 0x15);
    drawbox(0x57, 0x59, 0x91, 0x14);
    drawtext(bigfont, "Quit?", 0x61, 0x5e, false);
    for (int i = 0; i < 2; i++)
    {
        drawedge(lefts[i], 0x5e, 0x21, 10);
        if (i == (int) yes)
        {
            drawtext(smallfont, names[i], lefts[i] + 4, 0x61, true);
            drawtext(smallfont, names[i], lefts[i] + 2, 0x5f, false);
        }
        else
            drawtext(smallfont, names[i], lefts[i] + 3, 0x60, false);
    }
}

static bool confirmquit (int current)
{
    bool yes = false, moved = false;

    Triad_WaitRelease();
    while (1)
    {
        ControlInfo ci;

        drawbackground(0, 0, 320, 200);
        mainscreen.draw(current);
        drawcursor(mainscreen, 13 * current);
        drawquit(yes);
        showpage();
        VL_Delay(5);
        IN_ProcessEvents();
        ReadAnyControl(&ci);

        if (Keyboard[sc_Y])
            return true;
        if (Keyboard[sc_N] || Keyboard[sc_Escape] || ci.button1)
            break;
        if (ci.button0 || Keyboard[sc_Enter] || Keyboard[sc_Space])
        {
            if (yes)
                return true;
            break;
        }
        if (ci.dir == dir_None)
            moved = false;
        else if (!moved && (ci.dir == dir_West || ci.dir == dir_East))
        {
            yes = !yes;
            moved = true;
        }
    }
    Triad_WaitRelease();
    return false;
}

int Triad_Menu (bool ingame)
{
    int which = 0;

    if (background == NULL)
    {
        int size;

        background = Triad_Data(Triad_Lump("MMBK"), &size);
        smallfont = Triad_Data(Triad_Lump("SMALLFON"), NULL);
        bigfont = Triad_Data(Triad_Lump("BIGFONT"), NULL);
        if (background == NULL || size < 2 + 64000 || smallfont == NULL || bigfont == NULL)
            Quit("The menu is damaged in ROTT.WAD.");
        makeshadows();
    }
    VL_SetPalette(triadpalette, true);
    if (ingame)
        which = M_BACK;

    while (1)
    {
        switch (runmenu(mainscreen, which))
        {
            case M_NEWGAME:
                Triad_WaitRelease();
                return TRIADMENU_NEWGAME;
            case M_SOUND:
                runsoundmenu();
                break;
            case M_CONTROL:
                runemptymenu(controlscreen);
                break;
            case M_LOAD:
            case M_SAVE:
                runemptymenu(slotscreen);
                break;
            case M_VIEW:
                runviewmenu();
                break;
            case M_BACK:
                Triad_WaitRelease();
                return ingame ? TRIADMENU_BACK : TRIADMENU_TITLE;
            case M_QUIT:
                if (confirmquit(which))
                    Triad_Quit();
                break;
            case -1:
                if (ingame)
                {
                    Triad_WaitRelease();
                    return TRIADMENU_BACK;
                }
                if (confirmquit(which))
                    Triad_Quit();
                break;
            default:                    // Read This! and View Scores are empty
                break;
        }
    }
}
