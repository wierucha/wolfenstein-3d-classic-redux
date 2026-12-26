// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Map of the rooms that the player has seen and the counter of kills, secrets and treasure.
// Both are optional, the original has neither.

#include <limits.h>

#include "wl_def.h"
#include "port.h"

#define MAPAREA     192         // size of the map on the screen, of 320x200
#define MAPLEFT     4
#define MAPTOP      4
#define MAXZOOM     6
#define TEXTLEFT    204
#define TEXTW       112

#define BLACK       0
#define DARKGRAY    0x1c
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
        case dr_lock2: return 11;               // silver key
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

// Shows what is known as big as possible, a whole floor fits with 3 pixels for a tile.
static void fitmap (void)
{
    int x1 = MAPSIZE, y1 = MAPSIZE, x2 = 0, y2 = 0;

    for (int x = 0; x < MAPSIZE; x++)
        for (int y = 0; y < MAPSIZE; y++)
            if (floorseen (x, y))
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
            else if (tile && nextto (x, y))
                plottile (x, y, wallcolor (tile == 64 ? pwalltile : tile & 0x3f));
            else if (!tile && seen[x][y])
                plottile (x, y, DARKGRAY);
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
    snprintf (text, sizeof(text), "Floor %d", gamestate.mapon + 1);
    line (text, YELLOW);
    fontnumber = 0;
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
    legend (11, "Silver key door");

    PrintY = 180;
    line (padhints ? "Any button: back" : "Any key: back", 7);
}

// The key of the map was pressed since the last call. Tab is also held for the debug keys.
boolean Map_KeyPressed (void)
{
    static boolean held;
    const boolean pressed = Keyboard[sc_Tab] && !DebugOk;
    const boolean open = port_map && pressed && !held && !demoplayback && !gamestate.victoryflag;

    held = pressed;
    return open;
}

void Map_Show (void)
{
    boolean padhints = IN_PadActive ();
    int blink = -1;

    CA_CacheGrChunk (STARTFONT);
    CA_CacheGrChunk (STARTFONT + 1);
    ClearMemory ();
    FinishPaletteShifts ();
    drawmap (padhints);

    // The button that opened the map has to be released first.
    boolean released = false;
    IN_ClearKeysDown ();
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
        if (!IN_JoyButtons ())
            released = true;
        else if (released)
            break;
        if (LastScan != sc_None || IN_MouseButtons ())
            break;
        VL_Delay (5);
    }

    // Do not shoot or open the menu with the same press.
    while (IN_JoyButtons () || IN_MouseButtons ())
    {
        IN_ProcessEvents ();
        VL_Delay (5);
    }
    IN_ClearKeysDown ();
    if (viewsize != 21)
        DrawPlayScreen ();
    SETFONTCOLOR (0, 15);
    lasttimecount = GetTimeCount ();
}

static char notice[40];
static Uint64 noticestart;

// Shows a line in the corner of the view for a moment
void Notice (const char *text)
{
    snprintf (notice, sizeof(notice), "%s", text);
    noticestart = 0;
}

static void drawcorner (const char *text, int line)
{
    const int x = (viewscreenx - (int) screenXofs) / (int) scaleFactor + 3, y = viewscreeny / (int) scaleFactor + 2 + line * 10;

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
        if (SDL_GetTicks () - noticestart < 1500)
            drawcorner (notice, port_counter && !counterhidden);
        else
            notice[0] = '\0';
    }
    if (!port_counter || counterhidden)
        return;

    char text[64];
    snprintf (text, sizeof(text), "K %d/%d  S %d/%d  T %d/%d", gamestate.killcount, gamestate.killtotal,
              gamestate.secretcount, gamestate.secrettotal, gamestate.treasurecount, gamestate.treasuretotal);
    drawcorner (text, 0);
}
