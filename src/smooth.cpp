// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Smooth motion: draws the moment between two steps of the game.
//
// The game runs in steps of 1/70 second (1/60 for the consoles). The state before and after the last step is known, so
// the picture is drawn for the time one tic ago, which always lies between the two. For the
// drawing the positions are replaced and put back afterwards, the game never sees them.

#include "wl_def.h"
#include "port.h"
#include "smooth.h"
#include "burger.h"
#include <math.h>

#define ANGLESCALE 20           // as in wl_agent.cpp

float smoothangle;

struct snapshot { fixed x, y; int step; };

static snapshot actors[MAXACTORS];
static word doors[MAXDOORS];
static float oldangle;
static int step;                // number of the current step
static int steptics;            // length of the last step, 0 = nothing to interpolate
static int32_t steptime;        // tic count at the end of the last step

static bool enabled (void)
{
    return port_smooth && (!demoplayback || SNESGAME) && !demorecord && !singlestep && !extravbls;
}

static double exacttime (void)
{
    return SDL_GetTicksNS() * 1e-9 * TickBase;
}

// The turning that is too small for a whole degree is kept in anglefrac.
static float exactangle (void)
{
    return player->angle - (float) anglefrac / ANGLESCALE;
}

void Smooth_Reset (void)
{
    steptics = 0;
}

void Smooth_BeginStep (void)
{
    step++;
    for (objtype *ob = player; ob; ob = ob->next)
    {
        snapshot &s = actors[ob - objlist];

        s.x = ob->x;
        s.y = ob->y;
        s.step = step;
    }
    memcpy(doors, doorposition, sizeof(doors));
    oldangle = exactangle();
}

void Smooth_EndStep (void)
{
    // A pause, a menu or a slow frame: do not glide over the gap
    steptics = tics < MAXTICS ? (int) tics : 0;
    steptime = lasttimecount;
    if (demoplayback && SNESGAME)
        steptics = SNESDEMOTICS;                // starts to glide at this moment
}

static fixed between (fixed from, fixed to, float t)
{
    // Nothing moves a whole tile in a step, this one was put somewhere else.
    if (abs(to - from) >= TILEGLOBAL)
        return to;
    return from + (fixed) ((to - from) * t);
}

void Smooth_Refresh (void)
{
    static fixed realx[MAXACTORS], realy[MAXACTORS];
    static word realdoors[MAXDOORS];

    if (!enabled() || !steptics || steptime != lasttimecount || fizzlein)
    {
        ThreeDRefresh();
        return;
    }

    float t = 1.0f - (float) ((steptime + (demoplayback ? SNESDEMOTICS - 1 : 0) - (exacttime() - 1.0)) / steptics);
    t = t < 0 ? 0 : t > 1 ? 1 : t;

    for (objtype *ob = player; ob; ob = ob->next)
    {
        const int i = (int) (ob - objlist);

        realx[i] = ob->x;
        realy[i] = ob->y;
        if (actors[i].step == step)
        {
            ob->x = between(actors[i].x, ob->x, t);
            ob->y = between(actors[i].y, ob->y, t);
        }
    }

    memcpy(realdoors, doorposition, sizeof(realdoors));
    for (int i = 0; i < doornum; i++)
        doorposition[i] = (word) (doors[i] + ((int) realdoors[i] - doors[i]) * t);

    float turned = exactangle() - oldangle;
    if (turned > ANGLES / 2)
        turned -= ANGLES;
    else if (turned < -ANGLES / 2)
        turned += ANGLES;
    smoothangle = oldangle + turned * t - player->angle;

    ThreeDRefresh();

    smoothangle = 0;
    memcpy(doorposition, realdoors, sizeof(realdoors));
    for (objtype *ob = player; ob; ob = ob->next)
    {
        const int i = (int) (ob - objlist);

        ob->x = realx[i];
        ob->y = realy[i];
    }
}

// The mouse moves until this moment, but the step ends at the last full tic. What came later belongs
// to the next step. Without this the view jumped for a moment whenever the tics and the refreshes
// of the screen met, on a 60 Hz screen mostly in the console versions with their 60 tics.
int Smooth_Share (int moved, float *rest)
{
    if (!enabled())
        return moved;
    if (!steptics)
        *rest = 0;                              // from before a pause or a menu

    const double late = SDL_clamp(exacttime() - lasttimecount, 0.0, 1.0);
    const float all = moved + *rest;
    const int share = (int) (all * tics / (tics + late));

    *rest = all - share;
    return share;
}

void Smooth_WaitForTic (void)
{
    if (!enabled() || !steptics)
        return;

    while ((int32_t) GetTimeCount() == lasttimecount)
    {
        const Uint64 start = SDL_GetTicksNS();

        Smooth_Refresh();

        // Without vertical sync this would run as fast as it can
        if (SDL_GetTicksNS() - start < SDL_NS_PER_MS * 2)
            SDL_Delay(2);
    }
}
