// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Map of the rooms that the player has seen and the counter of kills, secrets and treasure.
// Both are optional, the original has neither.

#include <limits.h>

#include "wl_def.h"
#include "burger.h"
#include "port.h"

#define MAPAREA     192         // size of the map on the screen, of 320x200
#define MAPLEFT     4
#define MAPTOP      4
#define MAXZOOM     6
#define TEXTLEFT    204
#define TEXTW       112

#define BLACK       0
#define DARKGRAY    (BURGER ? 8 : 0x1c)
#define WHITE       15
#define YELLOW      14

extern int DebugOk;

static byte seen[MAPSIZE][MAPSIZE];             // floor tiles that were on the screen
static int zoom, left, top;                     // size of a tile and the place of the first one

void Map_Forget (void)
{
    memset (seen, 0, sizeof(seen));
}

// Called after every frame. It is remembered with the map switched off too, it can be switched on later.
void Map_Look (void)
{
    if (demoplayback || gamestate.victoryflag)
        return;

    // A single ray can slip through the corner of a closed door and mark the room behind it. So only the
    // tiles count that are connected with the player by other visible tiles.
    static word next[MAPSIZE * MAPSIZE];
    static byte done[MAPSIZE][MAPSIZE];
    int count = 0;

    memset (done, 0, sizeof(done));
    done[player->tilex][player->tiley] = 1;
    next[count++] = player->tilex * MAPSIZE + player->tiley;
    for (int i = 0; i < count; i++)
    {
        static const int steps[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
        const int x = next[i] / MAPSIZE, y = next[i] % MAPSIZE;

        seen[x][y] = 1;
        for (int j = 0; j < 4; j++)
        {
            const int newx = x + steps[j][0], newy = y + steps[j][1];

            if (newx < 0 || newy < 0 || newx >= MAPSIZE || newy >= MAPSIZE || done[newx][newy] || !spotvis[newx][newy]
                || (tilemap[newx][newy] & 0x80 && !doorposition[tilemap[newx][newy] & 0x7f]))
                continue;
            done[newx][newy] = 1;
            next[count++] = newx * MAPSIZE + newy;
        }
    }
}

// Floor that was seen. The place of a door does not count, only what is behind it when it is open.
static boolean floorseen (int x, int y)
{
    return seen[x][y] && !tilemap[x][y];
}

// A code of the Super Nintendo version: everything that can be reached
void Map_ShowAll (void)
{
    static word next[MAPSIZE * MAPSIZE];
    static byte done[MAPSIZE][MAPSIZE];
    int count = 0;

    memset (done, 0, sizeof(done));
    done[player->tilex][player->tiley] = 1;
    next[count++] = player->tilex * MAPSIZE + player->tiley;
    for (int i = 0; i < count; i++)
        for (int x = next[i] / MAPSIZE - 1; x <= next[i] / MAPSIZE + 1; x++)
            for (int y = next[i] % MAPSIZE - 1; y <= next[i] % MAPSIZE + 1; y++)
            {
                if (x < 0 || y < 0 || x >= MAPSIZE || y >= MAPSIZE || done[x][y])
                    continue;
                const bool pushwall = *(mapsegs[1] + (y << mapshift) + x) == PUSHABLETILE;
                if (tilemap[x][y] && !(tilemap[x][y] & 0x80) && !pushwall)
                    continue;
                if (!tilemap[x][y] || tilemap[x][y] & 0x80)
                    seen[x][y] = 1;
                done[x][y] = 1;
                next[count++] = x * MAPSIZE + y;
            }
}

// The map is at the end of saved games, those without one are still valid.
static const char mapmark[4] = { 'M', 'A', 'P', '1' };

void Map_Save (FILE *file)
{
    byte bits[MAPSIZE * MAPSIZE / 8] = { 0 };

    for (int i = 0; i < MAPSIZE * MAPSIZE; i++)
        if (seen[i / MAPSIZE][i % MAPSIZE])
            bits[i / 8] |= 1 << i % 8;
    fwrite (mapmark, sizeof(mapmark), 1, file);
    fwrite (bits, sizeof(bits), 1, file);
}

void Map_Load (FILE *file)
{
    char mark[sizeof(mapmark)];
    byte bits[MAPSIZE * MAPSIZE / 8];

    Map_Forget ();
    if (fread (mark, sizeof(mark), 1, file) != 1 || memcmp (mark, mapmark, sizeof(mark))
        || fread (bits, sizeof(bits), 1, file) != 1)
        return;
    for (int i = 0; i < MAPSIZE * MAPSIZE; i++)
        seen[i / MAPSIZE][i % MAPSIZE] = bits[i / 8] >> i % 8 & 1;
}

// The average color of a wall, so that blue walls are blue on the map
static int wallcolor (int tile)
{
    static int colors[64];
    static const byte *source;

    if (source != PM_GetPage (0))               // other data
    {
        source = PM_GetPage (0);
        memset (colors, 0, sizeof(colors));
    }
    if (tile < 1 || tile > 63 || (tile - 1) * 2 >= PMSpriteStart)
        return DARKGRAY;
    if (!colors[tile])
    {
        const byte *const pixels = PM_GetPage ((tile - 1) * 2);
        int r = 0, g = 0, b = 0, best = DARKGRAY, distance = INT_MAX;

        for (int i = 0; i < TEXTURESIZE * TEXTURESIZE; i++)
        {
            const SDL_Color &c = gamepal[pixels[i]];
            r += c.r, g += c.g, b += c.b;
        }
        r /= TEXTURESIZE * TEXTURESIZE, g /= TEXTURESIZE * TEXTURESIZE, b /= TEXTURESIZE * TEXTURESIZE;

        // Dark walls have to stand out from the floor as well.
        const int bright = SDL_max (r, SDL_max (g, b));
        if (bright && bright < 190)
            r = r * 190 / bright, g = g * 190 / bright, b = b * 190 / bright;

        for (int i = 1; i < 255; i++)
        {
            const SDL_Color &c = gamepal[i];
            const int d = (c.r - r) * (c.r - r) + (c.g - g) * (c.g - g) + (c.b - b) * (c.b - b);
            if (d < distance)
                distance = d, best = i;
        }
        colors[tile] = best;
    }
    return colors[tile];
}

static int doorcolor (int door)
{
    switch (doorobjlist[door].lock)
    {
        case dr_lock1: return YELLOW;           // gold key
        case dr_lock2: return 13;               // silver key
        default:       return 3;
    }
}

static boolean nextto (int x, int y)
{
    for (int i = x - 1; i <= x + 1; i++)
        for (int j = y - 1; j <= y + 1; j++)
            if (i >= 0 && j >= 0 && i < MAPSIZE && j < MAPSIZE && floorseen (i, j))
                return true;
    return false;
}

// The easy game of the Super Nintendo version always shows the elevator
static boolean showexit (int x, int y)
{
    return SNESGAME && !Snes_IsBeta () && gamestate.difficulty == gd_baby && Burger_Exit (x, y) == 1;
}

// Shows what is known as big as possible, a whole floor fits with 3 pixels for a tile.
static void fitmap (void)
{
    int x1 = MAPSIZE, y1 = MAPSIZE, x2 = 0, y2 = 0;

    for (int x = 0; x < MAPSIZE; x++)
        for (int y = 0; y < MAPSIZE; y++)
            if (floorseen (x, y) || showexit (x, y))
            {
                x1 = SDL_min (x1, x - 1), x2 = SDL_max (x2, x + 1);
                y1 = SDL_min (y1, y - 1), y2 = SDL_max (y2, y + 1);
            }

    if (x2 < x1)                                // in a door at the start of an old saved game
        x1 = player->tilex - 1, x2 = x1 + 2, y1 = player->tiley - 1, y2 = y1 + 2;

    zoom = SDL_min (MAPAREA / SDL_max (x2 - x1 + 1, y2 - y1 + 1), MAXZOOM);
    left = MAPLEFT + (MAPAREA - (x1 + x2 + 1) * zoom) / 2;
    top = MAPTOP + (MAPAREA - (y1 + y2 + 1) * zoom) / 2;
}

static void plottile (int x, int y, int color)
{
    VWB_Bar (left + x * zoom, top + y * zoom, zoom, zoom, color);
}

static void drawtiles (void)
{
    for (int x = 0; x < MAPSIZE; x++)
        for (int y = 0; y < MAPSIZE; y++)
        {
            const int tile = tilemap[x][y];

            if (tile & 0x80 && nextto (x, y))
            {
                const int door = tile & 0x7f, px = left + x * zoom, py = top + y * zoom;
                const int width = zoom > 4 ? 2 : 1;

                plottile (x, y, DARKGRAY);
                if (doorobjlist[door].action == dr_open)
                    continue;
                if (doorobjlist[door].vertical)
                    VWB_Bar (px + (zoom - width) / 2, py, width, zoom, doorcolor (door));
                else
                    VWB_Bar (px, py + (zoom - width) / 2, zoom, width, doorcolor (door));
            }
            else if (tile & 0x80)
                continue;
            else if (tile && nextto (x, y) && macshowpush && MACGAME && *(mapsegs[1] + (y << mapshift) + x) == PUSHABLETILE)
                plottile (x, y, 12);            // the original has the face of the player there
            else if (tile && nextto (x, y))
                plottile (x, y, wallcolor (tile == 64 ? pwalltile : tile & 0x3f));
            else if (!tile && seen[x][y])
                plottile (x, y, DARKGRAY);
            else if (showexit (x, y))
                plottile (x, y, wallcolor (tile & 0x3f));
        }
}

// An arrow where the player stands, 5x5 for each of the 8 directions
static void drawplayer (int color)
{
    static const char *const up[5] =       { "..#..", ".###.", "#.#.#", "..#..", "..#.." };
    static const char *const upright[5] =  { ".####", "...##", "..#.#", ".#..#", "#...." };
    const int direction = (player->angle + 22) % 360 / 45;      // 0 = right, 1 = up and right ...
    const char *const *const shape = direction & 1 ? upright : up;
    const int arrowx = left + (int) ((int64_t) player->x * zoom >> TILESHIFT) - 2;
    const int arrowy = top + (int) ((int64_t) player->y * zoom >> TILESHIFT) - 2;

    for (int i = 0; i < 25; i++)
    {
        int x = i % 5, y = i / 5;

        if (shape[y][x] != '#')
            continue;
        // "up" is direction 2, "up and right" is 1, the others are turned to the left
        for (int turns = direction & 1 ? direction / 2 : (direction + 6) % 8 / 2; turns > 0; turns--)
        {
            const int old = x;
            x = y;
            y = 4 - old;
        }
        VWB_Bar (arrowx + x, arrowy + y, 1, 1, color);
    }
}

static void line (const char *text, int color)
{
    SETFONTCOLOR (color, BLACK);
    PrintX = TEXTLEFT;
    US_Print (text);
    US_Print ("\n");
}

static void lineof (const char *name, int found, int total)
{
    char text[32];

    snprintf (text, sizeof(text), "%s: %d of %d", name, found, total);
    line (text, found >= total ? YELLOW : WHITE);
    PrintY += 3;
}

static void legend (int color, const char *text)
{
    VWB_Bar (TEXTLEFT, PrintY + 3, 7, 3, color);
    SETFONTCOLOR (WHITE, BLACK);
    PrintX = TEXTLEFT + 11;
    US_Print (text);
    US_Print ("\n");
    PrintY += 2;
}

static void drawmap (boolean padhints)
{
    char text[32];

    VL_BarScaledCoord (0, 0, screenWidth, screenHeight, bordercol);
    VWB_Bar (MAPLEFT - 2, MAPTOP - 2, MAPAREA + 4, MAPAREA + 4, BLACK);
    VWB_Bar (TEXTLEFT - 4, MAPTOP - 2, TEXTW + 4, MAPAREA + 4, BLACK);
    fitmap ();
    drawtiles ();

    WindowX = TEXTLEFT;
    WindowW = TEXTW;
    PrintY = 10;
    fontnumber = 1;
    if (BURGER)
    {
        const bmapinfo_t &info = bdata.episodes[gamestate.episode].maps[gamestate.mapon];
        snprintf (text, sizeof(text), "Floor %d-%d", info.scenario, info.floor);
    }
    else
        snprintf (text, sizeof(text), "Floor %d", gamestate.mapon + 1);
    line (text, YELLOW);
    fontnumber = SMALLFONT;
    PrintY = 32;
    if (port_counter)
    {
        lineof ("Kills", gamestate.killcount, gamestate.killtotal);
        lineof ("Secrets", gamestate.secretcount, gamestate.secrettotal);
        lineof ("Treasure", gamestate.treasurecount, gamestate.treasuretotal);
    }
    PrintY = 84;
    legend (2 + 8, "You");
    legend (3, "Door");
    legend (YELLOW, "Gold key door");
    legend (13, "Silver key door");

    if (SNESGAME && !Snes_IsBeta ())
    {
        PrintY = 156;
        line ("Password:", 7);
        line (Snes_Password (), YELLOW);
    }
    PrintY = 180;
    line (padhints ? "\xe1 or \xec to close" : Map_Key () == sc_M ? "M or ESC to close" : "Tab or ESC to close", 7);
}

// Tab is only for players who use M for something else. In the prototypes of Rise of the Triad M is taken.
int Map_Key (void)
{
    return ROTT || Controls_KeyUsed (sc_M) ? sc_Tab : sc_M;
}

// The prototype of Rise of the Triad has codes with Tab and another key, so the map opens after a short press of Tab alone.
static boolean tabtyped (void)
{
    static boolean held, alone;
    static Uint64 start;

    if (Keyboard[sc_Tab])
    {
        if (!held)
        {
            held = alone = true;
            start = SDL_GetTicks ();
            LastScan = sc_Tab;
        }
        if (LastScan != sc_Tab)
            alone = false;
        return false;
    }
    const boolean typed = held && alone && SDL_GetTicks () - start < 500;
    held = false;
    return typed;
}

// The key of the map was pressed since the last call. Tab is also held for the debug keys.
boolean Map_KeyPressed (void)
{
    static boolean held;
    const boolean pressed = Keyboard[Map_Key ()] && !(DebugOk && Keyboard[sc_Tab]);
    const boolean open = (ROTT ? tabtyped () : pressed && !held) && port_map && !demoplayback && !gamestate.victoryflag;

    held = pressed;
    return open;
}

// Codes that have the key of the map in them: M, L and I together, and Tab, G and F10 in Spear of Destiny
static boolean keycode (void)
{
    return (Keyboard[sc_M] && Keyboard[sc_L] && Keyboard[sc_I] && !PROTO && !BURGER && !ROTT)
        || (gamelayout->spear && Keyboard[sc_Tab] && Keyboard[sc_G]);
}

// On the keyboard only the key of the map and Esc close it
static boolean closekey (boolean *held)
{
    const boolean down = Keyboard[Map_Key ()] || Keyboard[sc_Escape], pressed = down && !*held;

    *held = down;
    return pressed;
}

// The codes of the cartridge begin on the map. B and up also close it and up opens it again, so the rest of a code may
// come while the game goes on, if the buttons are pressed quickly one after another. Returns true if one was finished.
enum { CODE_A = 1 << 0, CODE_B = 1 << 1, CODE_R = 1 << 5 | 1 << 7, CODE_UP = 1 << 12 };

static int code, swappedcode, codelength, codeheld;
static Uint64 codetime;

static boolean checkcode (boolean onmap)
{
    static const struct { int button, value; } values[] = { { CODE_A, 3 }, { CODE_B, 2 }, { CODE_UP, 1 }, { CODE_R, 0 } };
    static const struct { ScanCode key; int button; } keys[] =
    {
        { sc_A, CODE_A }, { sc_S, CODE_B }, { sc_B, CODE_B }, { sc_R, CODE_R }, { sc_RShift, CODE_R }, { sc_UpArrow, CODE_UP }
    };
    int buttons = IN_JoyButtons ();

    for (size_t i = 0; i < lengthof(keys); i++)
        if (Keyboard[keys[i].key])
            buttons |= keys[i].button;

    const int pressed = buttons & ~codeheld;
    codeheld = buttons;
    if (codelength && SDL_GetTicks () - codetime > 1500)
        codelength = 0;
    if (!pressed || (!onmap && !codelength))
        return false;

    codetime = SDL_GetTicks ();
    if (pressed & ~(CODE_A | CODE_B | CODE_R | CODE_UP))
        codelength = 0;                         // a wrong one spoils the code
    else if (Snes_IsBeta ())
    {
        if (pressed & (CODE_A | CODE_B))
        {
            code = (code << 1 | (pressed & CODE_B ? 1 : 0)) & 0xff, codelength++;
            swappedcode = code ^ 0xff;
        }
    }
    else
        for (size_t i = 0; i < lengthof(values); i++)
            if (pressed & values[i].button)
            {
                const int value = values[i].value;

                code = (code << 2 | value) & 0xff, codelength++;
                swappedcode = (swappedcode << 2 | (value >= 2 ? value ^ 1 : value)) & 0xff;
            }

    if (codelength < (Snes_IsBeta () ? 8 : 4))
        return false;
    // On the controller of the console A is on the right and B at the bottom, other ones have them the other way around.
    // Both the letters and the places are right, no code is another one with the two swapped.
    if (!(Snes_IsBeta () ? Snes_BetaMapCode (code) || Snes_BetaMapCode (swappedcode) : Snes_MapCode (code) || Snes_MapCode (swappedcode)))
        return false;
    codelength = 0;
    return true;
}

void Map_CheckCode (void)
{
    if (SNESGAME && !demoplayback && !gamestate.victoryflag && checkcode (false))
        Burger_DrawStatus ();
}

// On the controller only B and up on the directional pad close it
static boolean closebutton (int *held)
{
    const int buttons = IN_JoyButtons () & (CODE_B | CODE_UP);
    const int pressed = buttons & ~*held;
    *held = buttons;
    return pressed != 0;
}

// Forgets all keys but the ones of the codes and the one that opened the map
static void keepkeys (void)
{
    static const ScanCode keys[] = { sc_M, sc_L, sc_I, sc_Tab, sc_G };
    boolean down[lengthof(keys)];

    for (size_t i = 0; i < lengthof(keys); i++)
        down[i] = Keyboard[keys[i]] != 0;
    IN_ClearKeysDown ();
    for (size_t i = 0; i < lengthof(keys); i++)
        Keyboard[keys[i]] = down[i];
}

void Map_Show (void)
{
    const boolean codes = SNESGAME;
    int held = ~0;
    boolean padhints = IN_PadActive ();
    int blink = -1;

    CA_CacheGrChunk (STARTFONT);
    CA_CacheGrChunk (STARTFONT + 1);
    ClearMemory ();
    FinishPaletteShifts ();
    drawmap (padhints);

    // The button that opened the map has to be released first.
    boolean keyheld = true, code = false;
    keepkeys ();
    while (1)
    {
        const int phase = SDL_GetTicks () / 300 % 2;

        IN_ProcessEvents ();
        if (padhints != IN_PadActive ())
        {
            padhints = IN_PadActive ();
            drawmap (padhints);
            blink = -1;
        }
        if (phase != blink)
        {
            blink = phase;
            drawplayer (phase ? 2 + 8 : 2);
            VW_UpdateScreen ();
        }
        code = keycode ();
        // MCCALL of the Macintosh begins with the key of the map
        if (code || closekey (&keyheld) || (MACGAME && Mac_CheckCheats ()))
            break;
        if ((codes && checkcode (true)) | closebutton (&held))
            break;
        VL_Delay (5);
    }

    // Do not shoot or open the menu with the same press.
    while (!code && (IN_JoyButtons () || IN_MouseButtons () || Keyboard[Map_Key ()] || Keyboard[sc_Escape]))
    {
        IN_ProcessEvents ();
        if (codes)
            checkcode (true);
        VL_Delay (5);
    }
    if (code)
        keepkeys ();
    else
        IN_ClearKeysDown ();
    if (viewsize != 21)
        DrawPlayScreen ();
    SETFONTCOLOR (0, 15);
    lasttimecount = GetTimeCount ();
}

static char notice[40];
static Uint64 noticestart;
static boolean noticecheat;             // in the letters of the cartridge

// Shows a line in the corner of the view for a moment
void Notice (const char *text, boolean cheat)
{
    noticecheat = cheat;
    snprintf (notice, sizeof(notice), "%s", text);
    noticestart = 0;
}

static void drawcorner (const char *text, int line)
{
    const int x = (viewscreenx - (int) screenXofs) / (int) scaleFactor + 3, y = (viewscreeny - (int) screenYofs) / (int) scaleFactor + 2 + line * 10;

    CA_CacheGrChunk (STARTFONT);
    fontnumber = 0;
    for (int i = 0; i < 2; i++)
    {
        SETFONTCOLOR (i ? WHITE : BLACK, BLACK);
        px = x + 1 - i;
        py = y + 1 - i;
        VWB_DrawPropString (text);
    }
}

// In the corner of the view, with the notice below
void DrawCounter (void)
{
    if (demoplayback || gamestate.victoryflag || !ingame)
        return;

    if (notice[0])
    {
        if (!noticestart)
            noticestart = SDL_GetTicks ();
        if (SDL_GetTicks () - noticestart >= 1500)
            notice[0] = '\0';
        else if (noticecheat)
            Burger_DrawMessage (notice);
        else
            drawcorner (notice, port_counter && !counterhidden);
    }
    if (!port_counter || counterhidden)
        return;

    char text[64];
    snprintf (text, sizeof(text), "K %d/%d  S %d/%d  T %d/%d", gamestate.killcount, gamestate.killtotal,
              gamestate.secretcount, gamestate.secrettotal, gamestate.treasurecount, gamestate.treasuretotal);
    drawcorner (text, 0);
}
