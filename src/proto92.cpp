// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// See proto92.h

#include "wl_def.h"

// The files list the same things as the later versions, but in another order and with gaps.
struct run_t { int first, count; };     // first = -1: not known or not used

static const run_t pics12[] = {
    {C_OPTIONSPIC, 8}, {C_MOUSELBACKPIC, 1}, {C_EASYPIC, 6}, {GETPSYCHEDPIC, 1}, {STATUSBARPIC, 2}, {CREDITSPIC, 1},
    {HIGHSCORESPIC, 1}, {KNIFEPIC, 41}, {PAUSEDPIC, 1}, {TILE8, 1}
};
static const run_t pics14[] = {
    {C_OPTIONSPIC, 8}, {C_MOUSELBACKPIC, 1}, {C_EASYPIC, 6}, {STATUSBARPIC, 4}, {HIGHSCORESPIC, 1}, {KNIFEPIC, 41},
    {PAUSEDPIC, 3}
};
static const run_t picsapril[] = {
    {H_BJPIC, 4}, {-1, 3}, {H_HEALPIC, 5}, {C_OPTIONSPIC, 8}, {C_MOUSELBACKPIC, 18}, {L_GUYPIC, 39}, {STATUSBARPIC, 4},
    {HIGHSCORESPIC, 1}, {KNIFEPIC, 41}, {PAUSEDPIC, 3}
};

// All builds begin like this, the later ones have more at the end
static const run_t sounds[] = { {HITWALLSND, 3}, {HEARTBEATSND, 5}, {FIRESND, 1}, {PLAYERDEATHSND, 43} };

static const run_t songs12[] = {
    {WONDERIN_MUS, 1}, {VICTORS_MUS, 1}, {SUSPENSE_MUS, 1}, {NAZI_NOR_MUS, 1}, {SALUTE_MUS, 1}, {POW_MUS, 1},
    {CORNER_MUS, 1}, {GETTHEM_MUS, 1}
};
static const run_t songsapril[] = {
    {WONDERIN_MUS, 1}, {ROSTER_MUS, 1}, {SUSPENSE_MUS, 1}, {NAZI_NOR_MUS, 1}, {URAHERO_MUS, 1}, {POW_MUS, 1},
    {CORNER_MUS, 1}, {GETTHEM_MUS, 1}, {TWELFTH_MUS, 1}, {ZEROHOUR_MUS, 1}, {VICMARCH_MUS, 1}, {WARMARCH_MUS, 1},
    {NAZI_RAP_MUS, 1}, {HEADACHE_MUS, 1}, {HITLWLTZ_MUS, 1}, {INTROCW3_MUS, 1}, {NAZI_OMI_MUS, 1}, {SEARCHN_MUS, 1},
    {VICTORS_MUS, 1}, {DUNGEON_MUS, 1}, {SALUTE_MUS, 1}
};

static const run_t sprites12[] = {
    {SPR_DEMO, 1}, {SPR_STAT_0, 40}, {SPR_GRD_S_1, 137}, {SPR_BOSS_W1, 10}, {SPR_KNIFEREADY, 20}
};
static const run_t sprites14[] = {
    {SPR_DEMO, 1}, {SPR_STAT_0, 40}, {SPR_GRD_S_1, 137}, {SPR_BOSS_W1, 11}, {SPR_KNIFEREADY, 20}
};
static const run_t sprites13[] = {      // mutants and officers are only pictures yet
    {SPR_DEMO, 1}, {SPR_STAT_0, 40}, {SPR_GRD_S_1, 137}, {SPR_MUT_S_1, 40}, {-1, 9}, {SPR_OFC_S_1, 45}, {SPR_OFC_DEAD, 4},
    {SPR_BOSS_W1, 11}, {SPR_KNIFEREADY, 20}
};
static const run_t sprites16[] = {
    {SPR_DEMO, 1}, {SPR_STAT_0, 48}, {-1, 8}, {SPR_GRD_S_1, 238}, {SPR_BOSS_W1, 11}, {SPR_KNIFEREADY, 20}
};

#define RUNS(list)  list, lengthof(list)

static const struct build_t
{
    int proto;
    const char *desc;
    int numoffsets, numwalls, numsprites, numsounds, numsongs;      // of the files
    const run_t *pics;    size_t numpicruns;
    const run_t *songs;   size_t numsongruns;
    const run_t *sprites; size_t numspriteruns;
} builds[] =
{
    { PROTO_MAR12, "Wolfenstein 3D, prototype of March 12, 1992", 427, 51, 208, 45, 8,
      RUNS(pics12), RUNS(songs12), RUNS(sprites12) },
    { PROTO_MAR14, "Wolfenstein 3D, prototype of March 14, 1992", 428, 52, 209, 46, 8,
      RUNS(pics14), RUNS(songs12), RUNS(sprites14) },
    { PROTO_APR13, "Wolfenstein 3D, prototype of April 13, 1992", 545, 60, 307, 51, 8,
      RUNS(picsapril), RUNS(songsapril), RUNS(sprites13) },
    { PROTO_APR16, "Wolfenstein 3D, prototype of April 16, 1992", 545, 64, 326, 52, 21,
      RUNS(picsapril), RUNS(songsapril), RUNS(sprites16) }
};

// Fills a table from logical to physical numbers, and the other way round if inverse is given.
static void fill (short *map, size_t size, const run_t *runs, size_t numruns, int first, int limit, short *inverse = NULL)
{
    int physical = first;

    for (size_t i = 0; i < size; i++)
        map[i] = -1;
    for (size_t i = 0; i < numruns; i++)
        for (int j = 0; j < runs[i].count && physical < limit; j++, physical++)
        {
            if (runs[i].first >= 0)
                map[runs[i].first + j] = (short) physical;
            if (inverse)
                inverse[physical] = (short) (runs[i].first < 0 ? -1 : runs[i].first + j);
        }
}

bool Proto_FindLayout (long numoffsets, int numwalls, int numsprites, long numaudio, gamelayout_t *layout)
{
    static short gfxmap[NUMCHUNKS], soundmap[LASTSOUND], musicmap[LASTMUSIC], sprmap[NUMSPRITES_LOGICAL], sprinv[400];

    for (const build_t &b : builds)
    {
        if (numoffsets != b.numoffsets || numwalls != b.numwalls || numsprites != b.numsprites
            || numaudio != 3 * b.numsounds + b.numsongs + 1)
            continue;

        for (const gamelayout_t &l : gamelayouts)
            if (!strcmp(l.name, "wl1a0"))
                *layout = l;

        fill (gfxmap, lengthof(gfxmap), b.pics, b.numpicruns, STARTPICS, b.numoffsets);
        for (int i = 0; i < STARTPICS; i++)
            gfxmap[i] = (short) i;
        fill (soundmap, lengthof(soundmap), sounds, lengthof(sounds), 0, b.numsounds);
        fill (musicmap, lengthof(musicmap), b.songs, b.numsongruns, 0, b.numsongs);
        fill (sprmap, lengthof(sprmap), b.sprites, b.numspriteruns, 0, b.numsprites, sprinv);

        layout->desc = b.desc;
        layout->proto = b.proto;
        layout->numchunks = b.numoffsets - 1;
        layout->lastsound = b.numsounds;
        layout->lastmusic = b.numsongs;
        layout->gfxmap = gfxmap;
        layout->soundmap = soundmap;
        layout->musicmap = musicmap;
        layout->sprmap = sprmap;
        layout->sprinv = sprinv;
        layout->numphysprites = b.numsprites;
        return true;
    }
    return false;
}

void Proto_Setup (void)
{
    static const statenum_t dying[] = {
        s_ofcdie1, s_ofcdie2, s_ofcdie3, s_ofcdie4, s_mutdie1, s_mutdie2, s_mutdie3, s_mutdie4
    };

    for (statenum_t s : dying)
        states[s].tictime = 15;
    states[s_ofcdie4].shapenum = SPR_OFC_DIE_3;
    states[s_mutshoot3].next = s_mutchase1;         // one shot at a time

    // Hans only stands there
    if (PROTO == PROTO_MAR12)
        states[s_bossstand].think = NULL;
}

const int *Proto_DigiMap (void)
{
    static const int march[] = {
        HALTSND, 0, -1, DEATHSCREAM1SND, 1, -1, DEATHSCREAM2SND, 2, -1, DEATHSCREAM3SND, 2, -1, DOGBARKSND, 3, -1,
        CLOSEDOORSND, 4, -1, OPENDOORSND, 5, -1, HITENEMYSND, 6, -1, TAKEDAMAGESND, 7, -1, ATKGATLINGSND, 8, 0,
        ATKMACHINEGUNSND, 8, 0, ATKPISTOLSND, 9, 0, LASTSOUND
    };
    static const int april13[] = {
        HALTSND, 0, -1, DEATHSCREAM1SND, 1, -1, DEATHSCREAM2SND, 2, -1, DEATHSCREAM3SND, 2, -1, DOGBARKSND, 3, -1,
        CLOSEDOORSND, 4, -1, OPENDOORSND, 5, -1, HITENEMYSND, 6, -1, TAKEDAMAGESND, 7, -1, ATKMACHINEGUNSND, 8, 0,
        ATKPISTOLSND, 9, 0, ATKGATLINGSND, 10, 0, PUSHWALLSND, 11, -1, DOGDEATHSND, 12, -1, LASTSOUND
    };
    static const int april16[] = {
        HALTSND, 0, -1, DEATHSCREAM1SND, 1, -1, DEATHSCREAM2SND, 2, -1, DEATHSCREAM3SND, 2, -1, DOGBARKSND, 3, -1,
        CLOSEDOORSND, 4, -1, OPENDOORSND, 5, -1, HITENEMYSND, 6, -1, TAKEDAMAGESND, 7, -1, ATKMACHINEGUNSND, 8, 0,
        ATKPISTOLSND, 9, 0, ATKGATLINGSND, 10, 0, PUSHWALLSND, 11, -1, DOGDEATHSND, 12, -1, SCHUTZADSND, 13, -1, LASTSOUND
    };

    return PROTOMARCH ? march : PROTO == PROTO_APR13 ? april13 : april16;
}

int Proto_Song (void)
{
    static const int april13[] = {
        GETTHEM_MUS, POW_MUS, SUSPENSE_MUS, GETTHEM_MUS, POW_MUS, SUSPENSE_MUS, GETTHEM_MUS, POW_MUS, CORNER_MUS, CORNER_MUS
    };
    static const int april16[] = {
        GETTHEM_MUS, SEARCHN_MUS, POW_MUS, SUSPENSE_MUS, GETTHEM_MUS, SEARCHN_MUS, POW_MUS, SUSPENSE_MUS,
        CORNER_MUS, CORNER_MUS,
        NAZI_OMI_MUS, NAZI_OMI_MUS, HEADACHE_MUS, HEADACHE_MUS, NAZI_OMI_MUS, NAZI_OMI_MUS, HEADACHE_MUS, HEADACHE_MUS,
        DUNGEON_MUS, DUNGEON_MUS,
        INTROCW3_MUS, NAZI_RAP_MUS, TWELFTH_MUS, ZEROHOUR_MUS, INTROCW3_MUS, NAZI_RAP_MUS, TWELFTH_MUS, ZEROHOUR_MUS,
        WARMARCH_MUS, HITLWLTZ_MUS
    };
    const int level = gamestate.mapon;

    if (level < 0 || level > 9)
        return GETTHEM_MUS;
    switch (PROTO)
    {
        case PROTO_MAR12:
            return GETTHEM_MUS;
        case PROTO_MAR14:
            return level >= 8 ? CORNER_MUS : level & 1 ? POW_MUS : GETTHEM_MUS;
        case PROTO_APR13:
            return april13[level];
        default:
            return april16[(gamestate.episode % 3) * 10 + level];
    }
}

void Proto_Colors (byte *ceiling, byte *floor)
{
    const int level = gamestate.episode * 10 + mapon;

    *floor = 0x19;
    *ceiling = 0x1d;
    if (PROTO == PROTO_APR13)
    {
        // The colors of the first ten levels only, the others read what is behind them
        static const byte behind[] = { 0x1f, 0x24, 0x29, 0x2e, 0, 0x1b, 0x08, 0x1b, 0x1c, 0 };

        if (level >= 10)
        {
            *floor = level == 19 ? 0xbf : 0x1d;
            *ceiling = level < 20 ? behind[level - 10] : 0;
        }
        else if (level == 9)
            *ceiling = 0xbf;
    }
    else if (PROTO == PROTO_APR16)
    {
        if (level == 9 || level == 29)
            *ceiling = 0xbf;
        else if (level >= 10 && level < 19)
            *ceiling = 0x4e;
    }
}

int Proto_BossHitPoints (void)
{
    switch (PROTO)
    {
        case PROTO_MAR12:
            return 1;           // his value is missing, so the program reads the next number
        case PROTO_MAR14:
            return 1000;
        case PROTO_APR13:
            return 500;
        default:
            return 750;
    }
}

/*
=============================================================================

                                SCREENS

=============================================================================
*/

static void message (int height, int color, const char *text)
{
    ClearSplitVWB ();
    WindowX = WindowY = 0;
    WindowW = 320;
    WindowH = 160;
    CA_CacheGrChunk (STARTFONT);
    fontnumber = 0;
    SETFONTCOLOR (0, 15);
    VWB_Bar (0, 0, 320, height, color);
    US_PrintCentered (text);
    VW_UpdateScreen ();
    VW_FadeIn ();
    IN_ClearKeysDown ();
    IN_Ack ();
    VW_FadeOut ();
}

bool Proto_LevelCompleted (void)
{
    if (!PROTOMARCH)
        return false;
    if (PROTO == PROTO_MAR14)
    {
        message (200 - STATUSLINES, VIEWCOLOR, "Put Level Completed stuff here");
        DrawPlayBorder ();
    }
    return true;
}

void Proto_Victory (void)
{
    StartCPMusic (PROTOMARCH ? VICTORS_MUS : URAHERO_MUS);
    message (200, 15, "You win!");
}

void Proto_Attention (void)
{
    VW_FadeOut ();
    ClearMScreen ();
    DrawStripes (10);

    CA_CacheGrChunk (STARTFONT + 1);
    fontnumber = 1;
    SETFONTCOLOR (READHCOLOR, BKGDCOLOR);
    PrintX = 110;
    PrintY = 15;
    US_Print ("Attention");

    SETFONTCOLOR (HIGHLIGHT, BKGDCOLOR);
    WindowX = PrintX = 40;
    PrintY = 60;
    US_Print ("This game is NOT shareware.\n");
    US_Print ("Please do not distribute it.\n");
    US_Print ("Thanks.\n\n");
    US_Print ("        Id Software\n");

    VW_UpdateScreen ();
    VW_FadeIn ();
    IN_Ack ();
}

void Proto_Preload (void)
{
    CA_CacheGrChunk (STARTFONT);
    fontnumber = 0;
    SETFONTCOLOR (0, 15);
    CenterWindow (10, 4);
    PrintY += 5;
    US_CPrint ("Preloading\nCache\n");
    VW_UpdateScreen ();
    VW_FadeIn ();
    IN_UserInput (70);
}

// random() of the compiler, which always begins with the same numbers
static uint32_t demoseed = 1;

int Proto_Random (int limit)
{
    uint32_t &seed = demoseed;

    seed = seed * 0x015a4e35 + 1;
    return (int) (((seed >> 16) & 0x7fff) * limit / 0x8000);
}

// They are never restarted, a demo begins with what the one before it has left.
void Proto_DemoSeed (int demonumber, bool loaded)
{
    static uint32_t seeds[4] = { 1 };

    if (!loaded)
        demoseed = seeds[demonumber & 3] ? seeds[demonumber & 3] : 1;
    else if ((demonumber & 3) < 3)
        seeds[(demonumber & 3) + 1] = demoseed;
}

bool Proto_HasDemo (void)
{
    char *const path = DataFilePath ("demo0.", extension);
    FILE *const file = fopen (path, "rb");

    free (path);
    if (file)
        fclose (file);
    return file != NULL;
}

// One round of the pictures, the demo and the scores until a key is pressed
void Proto_TitleLoop (void)
{
    const int seconds = PROTOMARCH ? 3 : 9;

    if (PROTO != PROTO_MAR12)
        StartCPMusic (INTROSONG);

    while (1)
    {
        CA_CacheScreen (TITLEPIC);
        if (screenfaded)
        {
            VW_UpdateScreen ();
            VW_FadeIn ();
        }
        else if (FizzleFade (screenBuffer, 0, 0, screenWidth, screenHeight, 20, true))
            break;
        if (IN_UserInput (TickBase * 3))
            break;

        CA_CacheScreen (CREDITSPIC);
        if (FizzleFade (screenBuffer, 0, 0, screenWidth, screenHeight, 20, true))
            break;
        if (IN_UserInput (TickBase * 3))
            break;

        if (Proto_HasDemo ())
        {
            PlayDemo (0);
            if (playstate == ex_abort)
                break;
        }
        VW_FadeOut ();
        if (screenHeight % 200 != 0)
            VL_ClearScreen (0);

        if (PROTO != PROTO_MAR12)
            StartCPMusic (PROTO == PROTO_MAR14 ? SALUTE_MUS : ROSTER_MUS);
        DrawHighScores ();
        VW_UpdateScreen ();
        VW_FadeIn ();
        if (IN_UserInput (TickBase * seconds))
            break;
        if (PROTO != PROTO_MAR12)
            StartCPMusic (INTROSONG);
    }
}
