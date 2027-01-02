// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// The two betas of Spear of Destiny that id Software sent to its testers on July 31 and August 19, 1992.
// Levels, sprites, sounds and rules work like in version 1.0. The pictures are in another order, some were
// not drawn yet, and the first beta has green menus in the style of Wolfenstein 3D.

#include "wl_def.h"
#include "port.h"

typedef struct
{
    short first, count;         // logical chunks that follow each other in the file, count 0 ends the list
} chunkrun_t;

static const chunkrun_t beta1[] =
{
    {0, 3}, {H_TOPWINDOWPIC, 4}, {C_OPTIONSPIC, 8}, {C_MOUSELBACKPIC, 5}, {C_LOADSAVEDISKPIC, 7}, {C_LEVELPIC, 5},
    {BJCOLLAPSE1PIC, 5}, {L_GUYPIC, 43}, {STATUSBARPIC, 4}, {HIGHSCORESPIC, 1}, {BOSSPIC1PIC, 4}, {KNIFEPIC, 41},
    {MUTANTBJPIC, 3}, {TILE8, 4}, {T_DEMO0, 5}, {0, 0}
};

static const chunkrun_t beta2[] =
{
    {0, 3}, {H_TOPWINDOWPIC, 4}, {C_BACKDROPPIC, 1}, {C_OPTIONSPIC, 8}, {C_MOUSELBACKPIC, 5}, {C_DISKLOADING1PIC, 6},
    {C_JOY1PIC, 2}, {BJCOLLAPSE1PIC, 5}, {L_GUYPIC, 43}, {STATUSBARPIC, 1}, {TITLE1PIC, 2}, {PG13PIC, 2},
    {HIGHSCORESPIC, 1}, {COPYPROTTOPPIC, 6}, {KNIFEPIC, 41}, {PAUSEDPIC, 2}, {TILE8, 4}, {T_DEMO0, 5}, {0, 0}
};

// Fills in the layout if the number of pictures is the one of a beta
bool SodBeta_FindLayout (long numoffsets, gamelayout_t *layout)
{
    static short gfxmap[NUMCHUNKS], lump[NUMLUMPS][NUMCHUNKS];
    const int beta = numoffsets == 143 ? 1 : numoffsets == 142 ? 2 : 0;
    int physical = 0;

    if (!beta)
        return false;

    for (int i = 0; i < NUMCHUNKS; i++)
        gfxmap[i] = -1;
    for (const chunkrun_t *run = beta == 1 ? beta1 : beta2; run->count; run++)
        for (int i = 0; i < run->count; i++)
            gfxmap[run->first + i] = (short) physical++;

    assert(physical == numoffsets - 1);

    // The screens load their pictures in groups, without the ones that are not there
    for (int l = 0; l < NUMLUMPS; l++)
    {
        int n = 0;

        if (layout->lumps[l] == NULL)
            continue;
        for (const short *i = layout->lumps[l]; *i != -1; i++)
            if (gfxmap[*i] != -1)
                lump[l][n++] = *i;
        lump[l][n] = -1;
        layout->lumps[l] = lump[l];
    }

    layout->gfxmap = gfxmap;
    layout->numchunks = physical;
    layout->sodbeta = beta;
    layout->desc = beta == 1 ? "Spear of Destiny, beta of July 31, 1992" : "Spear of Destiny, beta of August 19, 1992";
    return true;
}
