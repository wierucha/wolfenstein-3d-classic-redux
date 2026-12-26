// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// The view and the map of the November 1993 prototype of Rise of the Triad. See triad.h.

#include "wl_def.h"
#include "port.h"
#include "triad.h"
#include <math.h>

#define NUMSHADES   32                  // 0 is the brightest one

bool triadplanes = true;
int triadviewwidth = 320, triadviewheight = 200;
SDL_Color triadpalette[256];

static byte shades[NUMSHADES][256];
static const byte *floorpic, *ceilingpic;

struct column_t                         // what a column of the screen shows
{
    float height;                       // of the wall in pixels
    float maskheight;                   // of the wall with transparent parts in front of it, 0 = none
    int masklump, maskpixel;
};

static column_t *columns;
static int numcolumns;

static int viewwidth3d, viewheight3d, viewleft, viewtop;
static float focal;                     // in pixels
static float eyex, eyey, viewcosine, viewsine, viewangle;
static int farthest;                    // half the height of a wall that is as bright as possible
static byte *vbuf3d;
static unsigned pitch3d;

static const byte *texture (const char *name)
{
    int size;
    const byte *const data = Triad_Data(Triad_Lump(name), &size);

    if (data == NULL || size < 8 + 4096)
        Quit("%s is damaged in ROTT.WAD.", name);
    return data + 8;
}

void Triad_InitDraw (void)
{
    int size;
    const byte *const palette = Triad_Data(Triad_Lump("PAL"), &size);
    if (palette == NULL || size < 768)
        Quit("PAL is damaged in ROTT.WAD.");
    for (int i = 0; i < 256; i++)
    {
        // The VGA has six bits for each color
        triadpalette[i].r = (palette[3 * i] >> 2) * 255 / 63;
        triadpalette[i].g = (palette[3 * i + 1] >> 2) * 255 / 63;
        triadpalette[i].b = (palette[3 * i + 2] >> 2) * 255 / 63;
        triadpalette[i].a = 255;
    }

    const byte *const colormap = Triad_Data(Triad_Lump("COLORMAP"), &size);
    if (colormap == NULL || size < (int) sizeof(shades))
        Quit("COLORMAP is damaged in ROTT.WAD.");
    memcpy(shades, colormap, sizeof(shades));

    // Lights hardly get darker
    for (int i = NUMSHADES - 1; i >= 0; i--)
        for (int color = 0xea; color < 0xfa; color++)
            shades[i][color] = shades[i >> 3][color];

    floorpic = texture("FLOOR1");
    ceilingpic = texture("CEILING1");
}

// The brightness depends on the size, the size on the distance. height is in pixels of 320x200.
static const byte *shade (float height, bool side)
{
    int half = (int) (height / 2);

    if (half > 3 * triadviewheight / 2 - 1)
        half = 3 * triadviewheight / 2 - 1;

    const int level = 31 - half * (side ? 23 : 31) / farthest;
    return shades[level < (side ? 8 : 0) ? (side ? 8 : 0) : level > 31 ? 31 : level];
}

static void setupview (float between)
{
    // Not wider than the picture: the lines of the original reach to the sides of a wide screen
    const int width = triadviewwidth >= 320 ? (int) screenWidth : triadviewwidth * (int) scaleFactor;

    viewwidth3d = width;
    viewheight3d = triadviewheight * scaleFactor;
    viewleft = ((int) screenWidth - viewwidth3d) / 2;
    viewtop = ((int) screenHeight - viewheight3d) / 2;
    farthest = (((3 * triadviewheight / 2 - 1) >> 2) * 3) >> 2;
    if (farthest < 1)
        farthest = 1;

    if (numcolumns != viewwidth3d)
    {
        free(columns);
        numcolumns = viewwidth3d;
        columns = (column_t *) malloc(numcolumns * sizeof(*columns));
        CHECKMALLOCRESULT(columns);
    }

    viewangle = triadoldangle + (triadangle - triadoldangle) * between;
    viewcosine = cosf(viewangle * (float) M_PI / 180);
    viewsine = sinf(viewangle * (float) M_PI / 180);
    eyex = triadplayer.oldx + (triadplayer.x - triadplayer.oldx) * between - TRIADFOCAL * viewcosine;
    eyey = triadplayer.oldy + (triadplayer.y - triadplayer.oldy) * between + TRIADFOCAL * viewsine;

    // Half the width of the view at a distance of 1 is 65536 / 2 / (TRIADFOCAL + TRIADPLAYERSIZE)
    focal = triadviewwidth * scaleFactor * (TRIADFOCAL + 0x5800) / 65536.0f;
}

// The rows of the walls are stored from the middle to the top and to the bottom in turns, so the DOS program
// could draw two pixels at a time.
static int wallrow (int row)
{
    return row > 31 ? row * 2 - 63 : (31 - row) * 2;
}

// A column of 64 pixels around the middle of the view
static void drawwallcolumn (int x, float height, const byte *source, const byte *colors)
{
    // Very close walls do not get bigger
    const float limit = 2.0f * (3 * triadviewheight / 2 - 1) * scaleFactor;
    if (height > limit)
        height = limit;

    const float top = (viewheight3d - height) / 2, step = 64 / height;
    int y = (int) ceilf(top - 0.5f), end = (int) ceilf(top + height - 0.5f);

    if (y < 0)
        y = 0;
    if (end > viewheight3d)
        end = viewheight3d;

    float pos = (y + 0.5f - top) * step;
    for (byte *dest = vbuf3d + y * pitch3d + x; y < end; y++, dest += pitch3d, pos += step)
        *dest = colors[source[wallrow((int) pos & 63)]];
}

// The pictures with transparent parts have a list of the visible parts for each column.
static void drawposts (int x, float top, float scale, const byte *data, int size, int column, int topoffset,
                       const byte *colors, int bottom)
{
    int pos = (word) (data[8 + 2 * column] | data[9 + 2 * column] << 8);

    while (pos + 2 <= size && data[pos] != 0xff)
    {
        const int start = data[pos], length = data[pos + 1];
        const float first = top + (start - topoffset) * scale;
        int y = (int) ceilf(first - 0.5f), end = (int) ceilf(first + length * scale - 0.5f);

        pos += 2;
        if (pos + length > size)
            return;
        if (y < 0)
            y = 0;
        if (end > bottom)
            end = bottom;
        for (byte *dest = vbuf3d + y * pitch3d + x; y < end; y++, dest += pitch3d)
        {
            const int row = (int) ((y + 0.5f - first) / scale);
            *dest = colors[data[pos + (row < length ? row : length - 1)]];
        }
        pos += length;
    }
}

static int read16 (const byte *data)
{
    return (int16_t) (data[0] | data[1] << 8);
}

// Follows a ray from tile to tile. Everything is measured along the direction of the view, in tiles.
static void drawcolumn (int x)
{
    column_t &column = columns[x];
    const float right = (x + 0.5f - viewwidth3d / 2) / focal;
    const float rayx = viewcosine + viewsine * right, rayy = -viewsine + viewcosine * right;
    const float startx = eyex / TILEGLOBAL, starty = eyey / TILEGLOBAL;
    const float deltax = rayx ? fabsf(1 / rayx) : 1e30f, deltay = rayy ? fabsf(1 / rayy) : 1e30f;
    const int stepx = rayx < 0 ? -1 : 1, stepy = rayy < 0 ? -1 : 1;
    int tilex = (int) floorf(startx), tiley = (int) floorf(starty);
    float nextx = deltax * (rayx < 0 ? startx - tilex : tilex + 1 - startx);
    float nexty = deltay * (rayy < 0 ? starty - tiley : tiley + 1 - starty);

    column.height = 0;
    column.maskheight = 0;
    while (1)
    {
        const bool side = nextx < nexty;        // the wall runs from north to south
        float distance = side ? nextx : nexty;

        if (side)
        {
            tilex += stepx;
            nextx += deltax;
        }
        else
        {
            tiley += stepy;
            nexty += deltay;
        }
        if (tilex < 0 || tiley < 0 || tilex >= TRIADMAP || tiley >= TRIADMAP)
            return;

        const word tile = triadtiles[tilex][tiley];
        if (!tile)
        {
            triadseen[tilex][tiley] = true;
            continue;
        }

        int lump = tile & TT_NUMBER, pixel;

        if (tile & (TT_DOOR | TT_MASKED))
        {
            // These are in the middle of the tile
            distance += (side ? deltax : deltay) / 2;

            const float along = side ? starty + rayy * distance : startx + rayx * distance;
            const int alongtile = (int) floorf(along);
            float part = along - alongtile;

            triadseen[tilex][tiley] = true;
            if (alongtile != (side ? tiley : tilex))
                continue;                       // passes beside it

            if (tile & TT_DOOR)
            {
                const triaddoor_t &door = triaddoors[lump];
                const float open = door.position / 65535.0f;

                triadmapped[tilex][tiley] = true;
                if (door.split)
                {
                    if (part < 0.5f ? part >= 0.5f - open / 2 : part < 0.5f + open / 2)
                        continue;
                    part += part < 0.5f ? open / 2 : -open / 2;
                }
                else
                {
                    if (part < open)
                        continue;
                    part -= open;
                }
                lump = door.texture;
                pixel = (int) (part * 64);
            }
            else
            {
                pixel = (int) (part * 64);
                if (!side)
                    pixel = 63 - pixel;
                triadmapped[tilex][tiley] = true;
                if (!column.maskheight)
                {
                    column.maskheight = focal / distance;
                    column.masklump = lump;
                    column.maskpixel = pixel & 63;
                    continue;
                }
                lump++;                         // there is a second picture without holes for the next one behind it
            }
        }
        else
        {
            const float along = side ? starty + rayy * distance : startx + rayx * distance;

            pixel = (int) ((along - floorf(along)) * 64);
            if (side ? stepx < 0 : stepy > 0)
                pixel = 63 - pixel;
            triadmapped[tilex][tiley] = true;
        }

        int size;
        const byte *const data = Triad_Data(lump, &size);

        column.height = focal / (distance > 0.01f ? distance : 0.01f);
        if (data != NULL && size >= 8 + 4096)
            drawwallcolumn(x, column.height, data + 8 + (pixel & 63) * 64, shade(column.height / scaleFactor, side));
        return;
    }
}

static void drawplanes (void)
{
    const float limit = 2.0f * (3 * triadviewheight / 2 - 1) * scaleFactor;
    const int half = viewheight3d / 2;

    for (int y = 0; y < half; y++)
    {
        // One line above the horizon and one below it, both are equally far away
        byte *const above = vbuf3d + (half - 1 - y) * pitch3d, *const below = vbuf3d + (half + y) * pitch3d;

        if (!triadplanes)
        {
            for (int x = 0; x < viewwidth3d; x++)
                if (columns[x].height / 2 <= y + 0.5f)
                    above[x] = below[x] = 0x1d;
            continue;
        }

        const float distance = focal / 2 / (y + 0.5f), step = distance / focal, left = 0.5f - viewwidth3d / 2;
        const byte *const colors = shade(2 * (y + 0.5f) / scaleFactor, false);
        const float stepx = viewsine * step, stepy = viewcosine * step;

        // 16 bits after the point, whole numbers are tiles
        uint32_t posx = (uint32_t) (int64_t) (eyex + 65536 * (viewcosine * distance + stepx * left));
        uint32_t posy = (uint32_t) (int64_t) (eyey + 65536 * (-viewsine * distance + stepy * left));
        const float addx = 65536 * stepx, addy = 65536 * stepy;

        for (int x = 0; x < viewwidth3d; x++)
        {
            const float height = columns[x].height > limit ? limit : columns[x].height;

            if (height / 2 > y + 0.5f)
                continue;

            const uint32_t u = posx + (int32_t) (addx * x), v = posy + (int32_t) (addy * x);
            const unsigned pixel = ((u >> 10) & 63) * 64 + ((v >> 10) & 63);
            above[x] = colors[ceilingpic[pixel]];
            below[x] = colors[floorpic[pixel]];
        }
    }
}

struct sprite_t { float height, center; int lump; };

static sprite_t sprites[512];
static int numsprites;

static void addsprite (float x, float y, float size, int lump, const triadactor_t *ob)
{
    const float dx = x - eyex, dy = y - eyey;
    const float distance = dx * viewcosine - dy * viewsine - size, right = dx * viewsine + dy * viewcosine;

    if (distance < 0x5800 || numsprites == lengthof(sprites))
        return;

    sprite_t &sprite = sprites[numsprites++];

    sprite.center = viewwidth3d / 2 + right / distance * focal;
    sprite.height = focal * TILEGLOBAL / distance;
    if (ob != NULL && Triad_ActorRotates(*ob))
    {
        // The angle under which the player sees it
        const float across = (viewwidth3d / 2 - sprite.center) / scaleFactor / 8;
        int angle = (int) floorf(across + viewangle) - (ob->dir & 7) * 45 - 158;

        angle %= 360;
        lump += (angle < 0 ? angle + 360 : angle) / 45;
    }
    sprite.lump = lump;
}

static int comparesprites (const void *a, const void *b)
{
    const float x = ((const sprite_t *) a)->height, y = ((const sprite_t *) b)->height;

    return x < y ? -1 : x > y;
}

// Draws the columns that are behind or in front of the walls with transparent parts
static void drawsprite (const sprite_t &sprite, bool front)
{
    int size;
    const byte *const data = Triad_Data(sprite.lump, &size);
    if (data == NULL || size < 8)
        return;

    const int width = read16(data), leftoffset = read16(data + 4), topoffset = read16(data + 6);
    if (width <= 0 || size < 8 + 2 * width)
        return;

    const float scale = sprite.height / 64;
    const float left = sprite.center - sprite.height / 2 - leftoffset * scale;
    int x = (int) ceilf(left - 0.5f), end = (int) ceilf(left + width * scale - 0.5f);

    if (x < 0)
        x = 0;
    if (end > viewwidth3d)
        end = viewwidth3d;
    for (; x < end; x++)
    {
        const column_t &column = columns[x];
        const int source = (int) ((x + 0.5f - left) / scale);

        if (sprite.height > column.height && (sprite.height > column.maskheight) == front && source < width)
            drawposts(x, (viewheight3d - sprite.height) / 2, scale, data, size, source, topoffset, shades[0], viewheight3d);    // never darker
    }
}

static void drawmasked (void)
{
    for (int x = 0; x < viewwidth3d; x++)
    {
        const column_t &column = columns[x];
        int size;

        if (!column.maskheight)
            continue;

        const byte *const data = Triad_Data(column.masklump, &size);
        if (data == NULL || size < 8 + 2 * 64)
            continue;
        drawposts(x, (viewheight3d - column.maskheight) / 2, column.maskheight / 64, data, size, column.maskpixel, 0,
                  shade(column.maskheight / scaleFactor, false), viewheight3d);
    }
}

static void drawgun (void)
{
    int size;
    const byte *const data = Triad_Data(Triad_Lump("GUN1"), &size);
    if (data == NULL || size < 8)
        return;

    const int width = read16(data), leftoffset = read16(data + 4), topoffset = read16(data + 6);
    const int scale = 2 * scaleFactor, left = viewwidth3d / 2 - 64 * (int) scaleFactor - leftoffset * scale;

    if (width <= 0 || size < 8 + 2 * width)
        return;
    for (int i = 0; i < width * scale; i++)
        if (left + i >= 0 && left + i < viewwidth3d)
            drawposts(left + i, viewheight3d - 128.0f * scaleFactor, (float) scale, data, size, i / scale, topoffset,
                      shades[0], viewheight3d);
}

void Triad_DrawView (float between)
{
    setupview(between);

    vbuf3d = VL_LockSurface(screenBuffer);
    if (vbuf3d == NULL)
        return;
    pitch3d = bufferPitch;
    if (viewwidth3d < (int) screenWidth || viewheight3d < (int) screenHeight)
        memset(vbuf3d, 0, pitch3d * screenHeight);
    vbuf3d += viewtop * pitch3d + viewleft;

    memset(triadseen, 0, sizeof(triadseen));
    triadseen[triadplayer.tilex][triadplayer.tiley] = true;
    for (int x = 0; x < viewwidth3d; x++)
        drawcolumn(x);
    drawplanes();

    numsprites = 0;
    for (int i = 0; i < numtriadstatics; i++)
    {
        const triadstatic_t &item = triadstatics[i];
        const int x = (item.tilex << TILESHIFT) + TILEGLOBAL / 2, y = (item.tiley << TILESHIFT) + TILEGLOBAL / 2;

        if (triadseen[item.tilex][item.tiley]
            && !(item.bonus && abs(x - triadplayer.x) < TILEGLOBAL / 2 && abs(y - triadplayer.y) < TILEGLOBAL / 2))
        {
            addsprite((float) x, (float) y, 0x2000, item.lump, NULL);
        }
    }
    for (int i = 0; i < numtriadactors; i++)
    {
        const triadactor_t &ob = triadactors[i];
        bool visible = false;

        if (!ob.used)
            continue;
        for (int y = ob.tiley - 1; y <= ob.tiley + 1; y++)
            for (int x = ob.tilex - 1; x <= ob.tilex + 1; x++)
                if (x >= 0 && y >= 0 && x < TRIADMAP && y < TRIADMAP && triadseen[x][y])
                    visible = true;
        if (visible)
            addsprite(ob.oldx + (ob.x - ob.oldx) * between, ob.oldy + (ob.y - ob.oldy) * between, 0x4000,
                      Triad_ActorLump(ob), &ob);
    }
    qsort(sprites, numsprites, sizeof(*sprites), comparesprites);

    for (int i = 0; i < numsprites; i++)
        drawsprite(sprites[i], false);
    drawmasked();
    for (int i = 0; i < numsprites; i++)
        drawsprite(sprites[i], true);
    drawgun();

    VL_UnlockSurface(screenBuffer);
    VW_UpdateScreen();
}

/*
=============================================================================

                                MAP

=============================================================================
*/

// The corners between two walls that were seen
static void completemap (void)
{
    static bool corners[TRIADMAP][TRIADMAP];

    memset(corners, 0, sizeof(corners));
    for (int x = 1; x < TRIADMAP - 1; x++)
        for (int y = 1; y < TRIADMAP - 1; y++)
            for (int i = 0; i < 4; i++)
            {
                const int dx = i & 1 ? 1 : -1, dy = i & 2 ? 1 : -1;

                if (triadtiles[x][y] && triadmapped[x + dx][y] && triadmapped[x][y + dy] && !triadtiles[x + dx][y + dy])
                    corners[x][y] = true;
            }
    for (int x = 0; x < TRIADMAP; x++)
        for (int y = 0; y < TRIADMAP; y++)
            triadmapped[x][y] |= corners[x][y];
}

static void drawmap (float left, float top, float step)
{
    byte *const vbuf = VL_LockSurface(screenBuffer);

    if (vbuf == NULL)
        return;
    for (int y = 0; y < (int) screenHeight; y++)
    {
        const float posy = top + (y + 0.5f) / scaleFactor * step;
        byte *const dest = vbuf + y * bufferPitch;

        for (int x = 0; x < (int) screenWidth; x++)
        {
            const float posx = left + (x + 0.5f - (int) screenXofs) / scaleFactor * step;
            const int tilex = (int) floorf(posx), tiley = (int) floorf(posy);

            dest[x] = 0;
            if (tilex < 0 || tiley < 0 || tilex >= TRIADMAP || tiley >= TRIADMAP || !triadmapped[tilex][tiley])
                continue;

            const word tile = triadtiles[tilex][tiley];
            const int lump = tile & TT_DOOR ? triaddoors[tile & TT_NUMBER].texture
                           : (tile & TT_NUMBER) + (tile & TT_MASKED ? 1 : 0);
            int size;
            const byte *const data = Triad_Data(lump, &size);
            const int row = (int) ((posy - tiley) * 64) & 63;

            if (data != NULL && size >= 8 + 4096)
                dest[x] = data[8 + ((int) ((posx - tilex) * 64) & 63) * 64 + wallrow(row)];
        }
    }
    VL_UnlockSurface(screenBuffer);
    VW_UpdateScreen();
}

static float limit (float value, float low, float high)
{
    return value < low ? low : value > high ? high : value;
}

void Triad_ShowMap (void)
{
    enum { UP = 1 << 12, RIGHT = 1 << 13, DOWN = 1 << 14, LEFT = 1 << 15 };
    float step = 0.25f;                 // tiles for a pixel of 320x200
    float centerx = limit(triadplayer.x / 65536.0f, 160 * step, TRIADMAP - 160 * step);
    float centery = limit(triadplayer.y / 65536.0f, 100 * step, TRIADMAP - 100 * step);
    Uint64 last = SDL_GetTicks();

    completemap();
    Triad_WaitRelease();
    while (1)
    {
        IN_ProcessEvents();

        const int buttons = IN_JoyButtons();
        const Uint64 now = SDL_GetTicks();
        const float time = (now - last) / 1000.0f;
        float movex, movey, zoom, unused;

        last = now;
        if (Keyboard[sc_Escape] || Keyboard[sc_BackSpace] || Keyboard[sc_Tab] || Keyboard[sc_Enter] || Keyboard[sc_Space]
            || (buttons & ~(UP | RIGHT | DOWN | LEFT)))
        {
            break;
        }

        IN_GetRawStick(0, &movex, &movey);
        IN_GetRawStick(1, &unused, &zoom);
        const float deadzone = port_deadzone / 100.0f;
        if (fabsf(movex) < deadzone)
            movex = 0;
        if (fabsf(movey) < deadzone)
            movey = 0;
        if (fabsf(zoom) < deadzone)
            zoom = 0;

        movex += (Keyboard[sc_RightArrow] || (buttons & RIGHT)) - (Keyboard[sc_LeftArrow] || (buttons & LEFT));
        movey += (Keyboard[sc_DownArrow] || (buttons & DOWN)) - (Keyboard[sc_UpArrow] || (buttons & UP));
        zoom += (Keyboard[SDLK_MINUS] ? 1 : 0) - (Keyboard[SDLK_EQUALS] ? 1 : 0);

        step = limit(step * (1 + 1.5f * time * zoom), 0.02f, 0.75f);
        centerx = limit(centerx + movex * 160 * step * time, 0, TRIADMAP);
        centery = limit(centery + movey * 160 * step * time, 0, TRIADMAP);
        drawmap(centerx - 160 * step, centery - 100 * step, step);
        VL_Delay(5);
    }
    IN_ClearKeysDown();
}
