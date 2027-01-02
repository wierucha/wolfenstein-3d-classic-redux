// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// See rott0993.h. The rules of the game are those of Wolfenstein 1.4, new are the textures of the floor
// and the ceiling, the pictures and the last maps.

#include "wl_def.h"
#include "port.h"

#define NUMPLANEPAGES 105               // the pages the keys go through, all are walls

static int planepage[2] = { 0, 8 };     // ceiling, floor
static int nextpage[2];
static int planemode;                   // 0 = both, 1 = floor, 2 = ceiling, 3 = none
static int planeheight;                 // the pages are reset when the view changes

bool Rott_FindLayout (gamelayout_t *layout, long numoffsets, bool newmaps)
{
    static short gfxmap[NUMCHUNKS];

    if (numoffsets != 148 || !layout->goodtimes)
        return false;

    // Two pictures of the manual are gone
    for (int i = 0; i < NUMCHUNKS; i++)
    {
        const int physical = layout->gfxmap[i];

        gfxmap[i] = (short) (i < STARTPICS || physical == -1 ? physical : physical < 5 ? -1 : physical - 2);
    }
    layout->gfxmap = gfxmap;
    layout->numchunks = 147;
    layout->rott = newmaps;
    layout->desc = newmaps ? "Rise of the Triad, prototype of September 1993" : "Wolfenstein 3D, source license";
    return true;
}

static bool pressed (ScanCode key)
{
    if (!Keyboard[key] || Controls_KeyUsed (key))       // A is a key to move in the modern controls
        return false;
    Keyboard[key] = false;
    return true;
}

// The keys of the developers
void Rott_CheckKeys (void)
{
    const bool nextsprite = pressed (sc_J), turn = pressed (sc_A), weak = pressed (sc_K);

    for (objtype *ob = player->next; ob && (nextsprite || turn || weak); ob = ob->next)
    {
        if ((!ob->active && !AreaByPlayer (ob->areanumber))
            || abs (ob->tilex - player->tilex) > 2 || abs (ob->tiley - player->tiley) > 2)
            continue;

        if (nextsprite)
        {
            const int shape = gamelayout->sprmap[ob->state->shapenum] + 1;
            ob->state->shapenum = gamelayout->sprinv[shape > 255 ? 1 : shape];
        }
        if (turn)
        {
            ob->dir = (dirtype) (ob->dir + 1);
            if (ob->dir >= nodir)
                ob->dir = east;
        }
        if (weak)
            ob->hitpoints = 0;
    }

    const bool guard = pressed (sc_M), dog = pressed (sc_L);
    if (guard || dog)
    {
        const int x = player->tilex + 1, y = player->tiley + 1;

        if (tilemap[x][y] || actorat[x][y] || objcount >= 150 - 1)
            SD_PlaySound (NOWAYSND);
        else if (guard)
            SpawnStand (en_guard, x, y, 0);
        else if (!tilemap[x + 1][y] && !actorat[x + 1][y])
            SpawnPatrol (en_dog, x, y, 0);
    }

    static const ScanCode planekeys[2] = { sc_C, sc_F };
    for (int i = 0; i < 2; i++)
        if (pressed (planekeys[i]))
        {
            planepage[i] = nextpage[i];
            nextpage[i] = (nextpage[i] + 1) % NUMPLANEPAGES;
        }

    static const ScanCode modekeys[4] = { sc_7, sc_8, sc_9, sc_0 };
    for (int i = 0; i < 4; i++)
        if (pressed (modekeys[i]))
            planemode = i;
}

void Rott_NextPlaneMode (void)
{
    static const char *const names[4] = { "Textures on floor and ceiling", "Texture on floor", "Texture on ceiling", "No textures" };

    planemode = (planemode + 1) % 4;
    Notice (names[planemode]);
}

// One row above and one below the horizon at a time, both are equally far away
void Rott_DrawPlanes (byte *vbuf, unsigned vbufPitch)
{
    const int halfheight = viewheight / 2;

    if (planemode == 3)
        return;
    if (planeheight != viewheight)
    {
        planeheight = viewheight;
        planepage[0] = 0;
        planepage[1] = 8;
    }

    const byte *const ceiling = planemode == 1 ? NULL : PM_GetTexture (planepage[0]);
    const byte *const floor = planemode == 2 ? NULL : PM_GetTexture (planepage[1]);

    for (int y = 0; y < halfheight; y++)
    {
        const double height = y ? y : 0.5;
        const double length = GLOBAL1 / 2 * (double) scale / height;
        const double step = 0.5 / height;
        const int32_t xstep = (int32_t) lround (viewsin * step), ystep = (int32_t) lround (viewcos * step);
        uint32_t x = (uint32_t) (int64_t) (viewx + length / GLOBAL1 * viewcos) - (uint32_t) xstep * (viewwidth / 2);
        uint32_t y0 = (uint32_t) (int64_t) (viewy - length / GLOBAL1 * viewsin) - (uint32_t) ystep * (viewwidth / 2);
        byte *const top = vbuf + (halfheight - 1 - y) * vbufPitch, *const bottom = vbuf + (halfheight + y) * vbufPitch;

        for (int column = 0; column < viewwidth; column++, x += xstep, y0 += ystep)
        {
            if (wallheight[column] >> 3 > y)
                continue;

            const unsigned pixel = (y0 >> 4 & 0xfc0) + (x >> 10 & 0x3f);
            if (ceiling)
                top[column] = ceiling[pixel];
            if (floor)
                bottom[column] = floor[pixel];
        }
    }
}
