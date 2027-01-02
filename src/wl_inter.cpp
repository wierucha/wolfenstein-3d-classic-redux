// WL_INTER.C

#include "wl_def.h"
#include "burger.h"
#include "pc98.h"

LRstruct LevelRatios[MAXLRPACK];
int32_t lastBreathTime = 0;

void Write (int x, int y, const char *string);

//==========================================================================

/*
==================
=
= CLearSplitVWB
=
==================
*/

void
ClearSplitVWB (void)
{
    WindowX = 0;
    WindowY = 0;
    WindowW = 320;
    WindowH = 160;
}


//==========================================================================

////////////////////////////////////////////////////////
//
// End of Spear of Destiny
//
////////////////////////////////////////////////////////

void
EndScreen (int palette, int screen)
{
    SDL_Color pal[256];
    CA_CacheScreen (screen);
    VW_UpdateScreen ();
    CA_CacheGrChunk (palette);
    VL_ConvertPalette(grsegs[palette], pal, 256);
    VL_FadeIn (0, 255, pal, 30);
    UNCACHEGRCHUNK (palette);
    IN_ClearKeysDown ();
    IN_Ack ();
    VW_FadeOut ();
}


void
EndSpear (void)
{
    SDL_Color pal[256];

    EndScreen (END1PALETTE, ENDSCREEN11PIC);

    CA_CacheScreen (ENDSCREEN3PIC);
    VW_UpdateScreen ();
    CA_CacheGrChunk (END3PALETTE);
    VL_ConvertPalette(grsegs[END3PALETTE], pal, 256);
    VL_FadeIn (0, 255, pal, 30);
    UNCACHEGRCHUNK (END3PALETTE);
    fontnumber = 0;
    fontcolor = 0xd0;
    WindowX = 0;
    WindowW = 320;
    PrintX = 0;
    PrintY = 180;
    US_CPrint (STR_ENDGAME1 "\n");
    US_CPrint (STR_ENDGAME2);
    VW_UpdateScreen ();
    IN_UserInput(700);

    PrintX = 0;
    PrintY = 180;
    VWB_Bar (0, 180, 320, 20, 0);
    US_CPrint (STR_ENDGAME3 "\n");
    US_CPrint (STR_ENDGAME4);
    VW_UpdateScreen ();
    IN_UserInput(700);

    VW_FadeOut ();

    EndScreen (END4PALETTE, ENDSCREEN4PIC);
    EndScreen (END5PALETTE, ENDSCREEN5PIC);
    EndScreen (END6PALETTE, ENDSCREEN6PIC);
    EndScreen (END7PALETTE, ENDSCREEN7PIC);
    EndScreen (END8PALETTE, ENDSCREEN8PIC);
    EndScreen (END9PALETTE, ENDSCREEN9PIC);

    EndScreen (END2PALETTE, ENDSCREEN12PIC);

    MainMenu[savegame].active = 0;
}

//==========================================================================

/*
==================
=
= Victory
=
==================
*/

void
Victory (void)
{
    if (PROTO)
    {
        Proto_Victory ();
        return;
    }

    if (gamelayout->spear_demo)
    {
        return;
    }

    int32_t sec;
    int i, min, kr, sr, tr, x;
    char tempstr[16];

#define RATIOX  6
#define RATIOY  14
#define TIMEX   14
#define TIMEY   8


    if (gamelayout->spear)
    {
        StartCPMusic (XTHEEND_MUS);

        CA_CacheGrChunk (BJCOLLAPSE1PIC);
        CA_CacheGrChunk (BJCOLLAPSE2PIC);
        CA_CacheGrChunk (BJCOLLAPSE3PIC);
        CA_CacheGrChunk (BJCOLLAPSE4PIC);

        VWB_Bar (0, 0, 320, 200, VIEWCOLOR);
        VWB_DrawPic (124, 44, BJCOLLAPSE1PIC);
        VW_UpdateScreen ();
        VW_FadeIn ();
        VW_WaitVBL (2 * 70);
        VWB_DrawPic (124, 44, BJCOLLAPSE2PIC);
        VW_UpdateScreen ();
        VW_WaitVBL (105);
        VWB_DrawPic (124, 44, BJCOLLAPSE3PIC);
        VW_UpdateScreen ();
        VW_WaitVBL (105);
        VWB_DrawPic (124, 44, BJCOLLAPSE4PIC);
        VW_UpdateScreen ();
        VW_WaitVBL (3 * 70);

        UNCACHEGRCHUNK (BJCOLLAPSE1PIC);
        UNCACHEGRCHUNK (BJCOLLAPSE2PIC);
        UNCACHEGRCHUNK (BJCOLLAPSE3PIC);
        UNCACHEGRCHUNK (BJCOLLAPSE4PIC);
        VL_FadeOut (0, 255, 0, 17, 17, 5);
    }

    StartCPMusic (URAHERO_MUS);
    ClearSplitVWB ();
    CacheLump (LUMP_LEVELEND);
    CA_CacheGrChunk (STARTFONT);

    if (!gamelayout->spear)
    {
        CA_CacheGrChunk (C_TIMECODEPIC);
    }

    VWB_Bar (0, 0, 320, screenHeight / scaleFactor - STATUSLINES + 1, VIEWCOLOR);
    if (bordercol != VIEWCOLOR)
        DrawStatusBorder (VIEWCOLOR);

    if (PC98)
        Pc98_DrawPicture (JP_YOUWIN, 0, 0);
    else
    {
        Write (18, 2, STR_YOUWIN);

        Write (TIMEX, TIMEY - 2, STR_TOTALTIME);

        Write (12, RATIOY - 2, "averages");

        Write (RATIOX + 8, RATIOY, STR_RATKILL);
        Write (RATIOX + 4, RATIOY + 2, STR_RATSECRET);
        Write (RATIOX, RATIOY + 4, STR_RATTREASURE);
    }

    VWB_DrawPic (8, 4, L_BJWINSPIC);


    for (kr = sr = tr = sec = i = 0; i < LRpack; i++)
    {
        sec += LevelRatios[i].time;
        kr += LevelRatios[i].kill;
        sr += LevelRatios[i].secret;
        tr += LevelRatios[i].treasure;
    }

    if (!gamelayout->spear)
    {
        kr /= LRpack;
        sr /= LRpack;
        tr /= LRpack;
    }
    else
    {
        kr /= 14;
        sr /= 14;
        tr /= 14;
    }

    min = sec / 60;
    sec %= 60;

    if (min > 99)
        min = sec = 99;

    i = TIMEX * 8 + 1;
    VWB_DrawPic (i, TIMEY * 8, L_NUM0PIC + (min / 10));
    i += 2 * 8;
    VWB_DrawPic (i, TIMEY * 8, L_NUM0PIC + (min % 10));
    i += 2 * 8;
    Write (i / 8, TIMEY, ":");
    i += 1 * 8;
    VWB_DrawPic (i, TIMEY * 8, L_NUM0PIC + (sec / 10));
    i += 2 * 8;
    VWB_DrawPic (i, TIMEY * 8, L_NUM0PIC + (sec % 10));
    VW_UpdateScreen ();

    intoa (kr, sizeof(tempstr), tempstr);
    x = RATIOX + 24 - (int) strlen(tempstr) * 2;
    Write (x, RATIOY, tempstr);

    intoa (sr, sizeof(tempstr), tempstr);
    x = RATIOX + 24 - (int) strlen(tempstr) * 2;
    Write (x, RATIOY + 2, tempstr);

    intoa (tr, sizeof(tempstr), tempstr);
    x = RATIOX + 24 - (int) strlen(tempstr) * 2;
    Write (x, RATIOY + 4, tempstr);

    if (!gamelayout->upload && !gamelayout->spear)
    {
        //
        // TOTAL TIME VERIFICATION CODE
        //
        if (gamestate.difficulty >= gd_medium)
        {
            VWB_DrawPic (30 * 8, TIMEY * 8, C_TIMECODEPIC);
            fontnumber = 0;
            fontcolor = READHCOLOR;
            PrintX = 30 * 8 - 3;
            PrintY = TIMEY * 8 + 8;
            PrintX += 4;
            tempstr[0] = (((min / 10) ^ (min % 10)) ^ 0xa) + 'A';
            tempstr[1] = (int) ((((sec / 10) ^ (sec % 10)) ^ 0xa) + 'A');
            tempstr[2] = (tempstr[0] ^ tempstr[1]) + 'A';
            tempstr[3] = 0;
            US_Print (tempstr);
        }
    }

    fontnumber = 1;

    VW_UpdateScreen ();
    VW_FadeIn ();

    IN_Ack ();

    VW_FadeOut ();
    if(screenHeight % 200 != 0)
        VL_ClearScreen(0);

    if (!gamelayout->spear)
    {
        UNCACHEGRCHUNK (C_TIMECODEPIC);
    }
    UnCacheLump (LUMP_LEVELEND);

    if (!gamelayout->spear)
    {
        EndText ();
    }
    else if (gamelayout->sodbeta)
    {
        if (gamelayout->sodbeta == 1)
            EndText ();             // the second one has no ending at all
    }
    else
    {
        EndSpear ();
    }
}


//==========================================================================

/*
==================
=
= PG13
=
==================
*/

void
PG13 (void)
{
    VW_FadeOut ();
    VWB_Bar (0, 0, 320, 200, 0x82);     // background
    if (PROTO)
    {
        VWB_Bar (0, 134, 320, 16, 0x70);
        VWB_Bar (0, 150, 320, 1, 0x87);
    }

    CA_CacheGrChunk (PG13PIC);
    VWB_DrawPic (216, 110, PG13PIC);
    VW_UpdateScreen ();

    UNCACHEGRCHUNK (PG13PIC);

    VW_FadeIn ();
    IN_UserInput (TickBase * 7);

    VW_FadeOut ();
}


//==========================================================================

void
Write (int x, int y, const char *string)
{
    static const int alpha[] = { L_NUM0PIC, L_NUM1PIC, L_NUM2PIC, L_NUM3PIC, L_NUM4PIC, L_NUM5PIC,
        L_NUM6PIC, L_NUM7PIC, L_NUM8PIC, L_NUM9PIC, L_COLONPIC, 0, 0, 0, 0, 0, 0, L_APIC, L_BPIC,
        L_CPIC, L_DPIC, L_EPIC, L_FPIC, L_GPIC, L_HPIC, L_IPIC, L_JPIC, L_KPIC,
        L_LPIC, L_MPIC, L_NPIC, L_OPIC, L_PPIC, L_QPIC, L_RPIC, L_SPIC, L_TPIC,
        L_UPIC, L_VPIC, L_WPIC, L_XPIC, L_YPIC, L_ZPIC
    };

    int i, ox, nx, ny, len = (int) strlen(string);
    unsigned char ch;

    ox = nx = x * 8;
    ny = y * 8;
    for (i = 0; i < len; i++)
    {
        if (string[i] == '\n')
        {
            nx = ox;
            ny += 16;
        }
        else
        {
            ch = string[i];
            if (ch >= 'a')
                ch -= ('a' - 'A');
            ch -= '0';

            switch (string[i])
            {
                case '!':
                    VWB_DrawPic (nx, ny, L_EXPOINTPIC);
                    nx += 8;
                    continue;

                case '\'':
                    if (gamelayout->gfxmap[L_APOSTROPHEPIC] != -1)
                        VWB_DrawPic (nx, ny, L_APOSTROPHEPIC);
                    nx += 8;
                    continue;

                case ' ':
                    break;

                case 0x3a:     // ':'
                    VWB_DrawPic (nx, ny, L_COLONPIC);
                    nx += 8;
                    continue;

                case '%':
                    VWB_DrawPic (nx, ny, L_PERCENTPIC);
                    break;

                default:
                    VWB_DrawPic (nx, ny, alpha[ch]);
            }
            nx += 16;
        }
    }
}


//
// Breathe Mr. BJ!!!
//
void
BJ_Breathe (void)
{
    static int which = 0, max = 10;
    int pics[2] = { L_GUYPIC, L_GUY2PIC };

    VL_Delay(5);
    if (PROTO)
        return;                             // he does not breathe yet

    if ((int32_t) GetTimeCount () - lastBreathTime > max)
    {
        which ^= 1;
        VWB_DrawPic (0, 16, pics[which]);
        VW_UpdateScreen ();
        lastBreathTime = GetTimeCount();
        max = 35;
    }
}



/*
==================
=
= LevelCompleted
=
= Entered with the screen faded out
= Still in split screen mode with the status bar
=
= Exit with the screen faded out
=
==================
*/

void
LevelCompleted (void)
{
#define VBLWAIT 30
#define PAR_AMOUNT      500
#define PERCENT100AMT   10000
    typedef struct
    {
        float time;
        char timestr[6];
    } times;

    int x, i, min, sec, ratio, kr, sr, tr;
    char tempstr[16];
    int32_t bonus, timeleft = 0;
    static const times wolfpartimes[] = {
        //
        // Episode One Par Times
        //
        {1.5, "01:30"},
        {2, "02:00"},
        {2, "02:00"},
        {3.5, "03:30"},
        {3, "03:00"},
        {3, "03:00"},
        {2.5, "02:30"},
        {2.5, "02:30"},
        {0, "??:??"},           // Boss level
        {0, "??:??"},           // Secret level

        //
        // Episode Two Par Times
        //
        {1.5, "01:30"},
        {3.5, "03:30"},
        {3, "03:00"},
        {2, "02:00"},
        {4, "04:00"},
        {6, "06:00"},
        {1, "01:00"},
        {3, "03:00"},
        {0, "??:??"},
        {0, "??:??"},

        //
        // Episode Three Par Times
        //
        {1.5, "01:30"},
        {1.5, "01:30"},
        {2.5, "02:30"},
        {2.5, "02:30"},
        {3.5, "03:30"},
        {2.5, "02:30"},
        {2, "02:00"},
        {6, "06:00"},
        {0, "??:??"},
        {0, "??:??"},

        //
        // Episode Four Par Times
        //
        {2, "02:00"},
        {2, "02:00"},
        {1.5, "01:30"},
        {1, "01:00"},
        {4.5, "04:30"},
        {3.5, "03:30"},
        {2, "02:00"},
        {4.5, "04:30"},
        {0, "??:??"},
        {0, "??:??"},

        //
        // Episode Five Par Times
        //
        {2.5, "02:30"},
        {1.5, "01:30"},
        {2.5, "02:30"},
        {2.5, "02:30"},
        {4, "04:00"},
        {3, "03:00"},
        {4.5, "04:30"},
        {3.5, "03:30"},
        {0, "??:??"},
        {0, "??:??"},

        //
        // Episode Six Par Times
        //
        {6.5, "06:30"},
        {4, "04:00"},
        {4.5, "04:30"},
        {6, "06:00"},
        {5, "05:00"},
        {5.5, "05:30"},
        {5.5, "05:30"},
        {8.5, "08:30"},
        {0, "??:??"},
        {0, "??:??"}
    };
    static const times spearpartimes[] = {
        //
        // SPEAR OF DESTINY TIMES
        //
        {1.5, "01:30"},
        {3.5, "03:30"},
        {2.75, "02:45"},
        {3.5, "03:30"},
        {0, "??:??"},           // Boss 1
        {4.5, "04:30"},
        {3.25, "03:15"},
        {2.75, "02:45"},
        {4.75, "04:45"},
        {0, "??:??"},           // Boss 2
        {6.5, "06:30"},
        {4.5, "04:30"},
        {2.75, "02:45"},
        {4.5, "04:30"},
        {6, "06:00"},
        {0, "??:??"},           // Boss 3
        {6, "06:00"},
        {0, "??:??"},           // Boss 4
        {0, "??:??"},           // Secret level 1
        {0, "??:??"},           // Secret level 2
    };
    static const times protopartimes[] = {
        {1.5, "01:30"}, {2, "02:00"}, {2, "02:00"}, {3.5, "03:30"}, {3, "03:00"}, {3, "03:00"}, {2.5, "02:30"},
        {2.5, "02:30"}, {0, "??:??"}, {3, "03:00"}, {0.5, "00:30"}
    };
    const times *const parTimes = gamelayout->spear ? spearpartimes : PROTO ? protopartimes : wolfpartimes;
    int partime = PROTO ? (gamestate.episode ? 10 : mapon) : gamestate.episode % 6 * 10 + mapon;

    // The second trilogy did not have its own times yet
    if (!PROTO && RULES <= 110 && partime >= 30 && parTimes[partime].time > 0)
        partime = 0;

    if (PROTO && Proto_LevelCompleted ())
        return;

    CacheLump (LUMP_LEVELEND);
    ClearSplitVWB ();           // set up for double buffering in split screen
    VWB_Bar (0, 0, 320, screenHeight / scaleFactor - STATUSLINES + 1, VIEWCOLOR);

    if (bordercol != VIEWCOLOR)
        DrawStatusBorder (VIEWCOLOR);

    if (!PROTO)
        StartCPMusic (ENDLEVEL_MUS);

//
// do the intermission
//
    IN_ClearKeysDown ();
    IN_StartAck ();

    VWB_DrawPic (0, 16, L_GUYPIC);

    if (PROTO || (!gamelayout->spear ? mapon < 8 : (mapon != 4 && mapon != 9 && mapon != 15 && mapon < 17)))
    {
        if (PC98)
        {
            Pc98_DrawPicture (JP_LEVELEND, 0, 0);
            VWB_DrawPic (0, 16, L_GUYPIC);
            Write (34, 7, "0");
        }
        else
        {
            Write (14, 2, "floor\ncompleted");

            Write (14, 7, STR_BONUS "     0");
            Write (16, 10, STR_TIME);
            Write (16, 12, STR_PAR);

            Write (9, 14, STR_RAT2KILL);
            Write (5, 16, STR_RAT2SECRET);
            Write (1, 18, STR_RAT2TREASURE);

            Write (26, 2, intoa (gamestate.mapon + 1, sizeof(tempstr), tempstr));
        }

        Write (26, 12, parTimes[partime].timestr);

        //
        // PRINT TIME
        //
        sec = gamestate.TimeCount / 70;

        if (sec > 99 * 60)      // 99 minutes max
            sec = 99 * 60;

        if (gamestate.TimeCount < parTimes[partime].time * 4200)
            timeleft = (int32_t) ((parTimes[partime].time * 4200) / 70 - sec);

        min = sec / 60;
        sec %= 60;

        i = 26 * 8;
        VWB_DrawPic (i, 10 * 8, L_NUM0PIC + (min / 10));
        i += 2 * 8;
        VWB_DrawPic (i, 10 * 8, L_NUM0PIC + (min % 10));
        i += 2 * 8;
        Write (i / 8, 10, ":");
        i += 1 * 8;
        VWB_DrawPic (i, 10 * 8, L_NUM0PIC + (sec / 10));
        i += 2 * 8;
        VWB_DrawPic (i, 10 * 8, L_NUM0PIC + (sec % 10));

        VW_UpdateScreen ();
        VW_FadeIn ();


        //
        // FIGURE RATIOS OUT BEFOREHAND
        //
        kr = sr = tr = 0;
        if (gamestate.killtotal)
            kr = (gamestate.killcount * 100) / gamestate.killtotal;
        if (gamestate.secrettotal)
            sr = (gamestate.secretcount * 100) / gamestate.secrettotal;
        if (gamestate.treasuretotal)
            tr = (gamestate.treasurecount * 100) / gamestate.treasuretotal;


        //
        // PRINT TIME BONUS
        //
        bonus = timeleft * PAR_AMOUNT;
        if (bonus)
        {
            for (i = 0; i <= timeleft; i++)
            {
                lntoa ((int32_t) i * PAR_AMOUNT, sizeof(tempstr), tempstr);
                x = 36 - (int) strlen(tempstr) * 2;
                Write (x, 7, tempstr);
                if (!(i % (PAR_AMOUNT / 10)))
                    SD_PlaySound (ENDBONUS1SND);
                if(!(i % (PAR_AMOUNT / 50))) VW_UpdateScreen ();
                while(SD_SoundPlaying ())
                    BJ_Breathe ();
                if (IN_CheckAck ())
                    goto done;
            }

            VW_UpdateScreen ();

            SD_PlaySound (ENDBONUS2SND);
            while (SD_SoundPlaying ())
                BJ_Breathe ();
        }


#define RATIOXX                37
        //
        // KILL RATIO
        //
        ratio = kr;
        for (i = 0; i <= ratio; i++)
        {
            intoa (i, sizeof(tempstr), tempstr);
            x = RATIOXX - (int) strlen(tempstr) * 2;
            Write (x, 14, tempstr);
            if (!(i % 10))
                SD_PlaySound (ENDBONUS1SND);
            if(!(i & 1)) VW_UpdateScreen ();
            while (SD_SoundPlaying ())
                BJ_Breathe ();

            if (IN_CheckAck ())
                goto done;
        }
        if (ratio >= 100)
        {
            VW_WaitVBL (VBLWAIT);
            SD_StopSound ();
            bonus += PERCENT100AMT;
            lntoa (bonus, sizeof(tempstr), tempstr);
            x = (RATIOXX - 1) - (int) strlen(tempstr) * 2;
            Write (x, 7, tempstr);
            VW_UpdateScreen ();
            SD_PlaySound (PERCENT100SND);
        }
        else if (!ratio)
        {
            VW_WaitVBL (VBLWAIT);
            SD_StopSound ();
            SD_PlaySound (NOBONUSSND);
        }
        else
            SD_PlaySound (ENDBONUS2SND);

        VW_UpdateScreen ();
        while (SD_SoundPlaying ())
            BJ_Breathe ();

        //
        // SECRET RATIO
        //
        ratio = sr;
        for (i = 0; i <= ratio; i++)
        {
            intoa (i, sizeof(tempstr), tempstr);
            x = RATIOXX - (int) strlen(tempstr) * 2;
            Write (x, 16, tempstr);
            if (!(i % 10))
                SD_PlaySound (ENDBONUS1SND);
            if(!(i & 1)) VW_UpdateScreen ();
            while (SD_SoundPlaying ())
                BJ_Breathe ();

            if (IN_CheckAck ())
                goto done;
        }
        if (ratio >= 100)
        {
            VW_WaitVBL (VBLWAIT);
            SD_StopSound ();
            bonus += PERCENT100AMT;
            lntoa (bonus, sizeof(tempstr), tempstr);
            x = (RATIOXX - 1) - (int) strlen(tempstr) * 2;
            Write (x, 7, tempstr);
            VW_UpdateScreen ();
            SD_PlaySound (PERCENT100SND);
        }
        else if (!ratio)
        {
            VW_WaitVBL (VBLWAIT);
            SD_StopSound ();
            SD_PlaySound (NOBONUSSND);
        }
        else
            SD_PlaySound (ENDBONUS2SND);
        VW_UpdateScreen ();
        while (SD_SoundPlaying ())
            BJ_Breathe ();

        //
        // TREASURE RATIO
        //
        ratio = tr;
        for (i = 0; i <= ratio; i++)
        {
            intoa (i, sizeof(tempstr), tempstr);
            x = RATIOXX - (int) strlen(tempstr) * 2;
            Write (x, 18, tempstr);
            if (!(i % 10))
                SD_PlaySound (ENDBONUS1SND);
            if(!(i & 1)) VW_UpdateScreen ();
            while (SD_SoundPlaying ())
                BJ_Breathe ();
            if (IN_CheckAck ())
                goto done;
        }
        if (ratio >= 100)
        {
            VW_WaitVBL (VBLWAIT);
            SD_StopSound ();
            bonus += PERCENT100AMT;
            lntoa (bonus, sizeof(tempstr), tempstr);
            x = (RATIOXX - 1) - (int) strlen(tempstr) * 2;
            Write (x, 7, tempstr);
            VW_UpdateScreen ();
            SD_PlaySound (PERCENT100SND);
        }
        else if (!ratio)
        {
            VW_WaitVBL (VBLWAIT);
            SD_StopSound ();
            SD_PlaySound (NOBONUSSND);
        }
        else
            SD_PlaySound (ENDBONUS2SND);
        VW_UpdateScreen ();
        while (SD_SoundPlaying ())
            BJ_Breathe ();


        //
        // JUMP STRAIGHT HERE IF KEY PRESSED
        //
done:   intoa (kr, sizeof(tempstr), tempstr);
        x = RATIOXX - (int) strlen(tempstr) * 2;
        Write (x, 14, tempstr);

        intoa (sr, sizeof(tempstr), tempstr);
        x = RATIOXX - (int) strlen(tempstr) * 2;
        Write (x, 16, tempstr);

        intoa (tr, sizeof(tempstr), tempstr);
        x = RATIOXX - (int) strlen(tempstr) * 2;
        Write (x, 18, tempstr);

        bonus = (int32_t) timeleft *PAR_AMOUNT +
            (PERCENT100AMT * (kr >= 100)) +
            (PERCENT100AMT * (sr >= 100)) + (PERCENT100AMT * (tr >= 100));

        GivePoints (bonus);
        lntoa (bonus, sizeof(tempstr), tempstr);
        x = 36 - (int) strlen(tempstr) * 2;
        Write (x, 7, tempstr);

        //
        // SAVE RATIO INFORMATION FOR ENDGAME
        //
        if (!PROTO)
        {
            LevelRatios[mapon].kill = kr;
            LevelRatios[mapon].secret = sr;
            LevelRatios[mapon].treasure = tr;
            LevelRatios[mapon].time = min * 60 + sec;
        }
    }
    else
    {
        if (!gamelayout->spear)
        {
            Write (14, 4, "secret floor\n completed!");
        }
        else if (!gamelayout->spear_demo)
        {
            switch (mapon)
            {
                case 4:
                    Write (14, 4, " trans\n" " grosse\n" STR_DEFEATED);
                    break;
                case 9:
                    Write (14, 4, "barnacle\n" "wilhelm\n" STR_DEFEATED);
                    break;
                case 15:
                    Write (14, 4, "ubermutant\n" STR_DEFEATED);
                    break;
                case 17:
                    Write (14, 4, " death\n" " knight\n" STR_DEFEATED);
                    break;
                case 18:
                    Write (13, 4, "secret tunnel\n" "    area\n" "  completed!");
                    break;
                case 19:
                    Write (13, 4, "secret castle\n" "    area\n" "  completed!");
                    break;
            }
        }

        Write (10, 16, "15000 bonus!");

        VW_UpdateScreen ();
        VW_FadeIn ();

        GivePoints (15000);
    }


    DrawScore ();
    VW_UpdateScreen ();

    lastBreathTime = GetTimeCount();
    IN_StartAck ();
    if (PROTO == PROTO_APR13)
        IN_UserInput (6 * 70);
    else while (!IN_CheckAck ())
        BJ_Breathe ();

//
// done
//
    if (gamelayout->spear_demo && gamestate.mapon == 1)
    {
        SD_PlaySound (BONUS1UPSND);

        CA_CacheGrChunk (STARTFONT + 1);
        Message ("This concludes your demo\n"
                 "of Spear of Destiny! Now,\n" "go to your local software\n" "store and buy it!");
        UNCACHEGRCHUNK (STARTFONT + 1);

        IN_ClearKeysDown ();
        IN_Ack ();
    }

    VW_FadeOut ();
    DrawPlayBorder();

    UnCacheLump (LUMP_LEVELEND);
}



//==========================================================================


/*
=================
=
= PreloadGraphics
=
= Fill the cache up
=
=================
*/

boolean
PreloadUpdate (unsigned current, unsigned total)
{
    unsigned w = WindowW - scaleFactor * 10;

    VWB_BarScaledCoord (WindowX + scaleFactor * 5, WindowY + WindowH - scaleFactor * 3,
        w, scaleFactor * 2, BLACK);
    w = ((int32_t) w * current) / total;
    if (w)
    {
        VWB_BarScaledCoord (WindowX + scaleFactor * 5, WindowY + WindowH - scaleFactor * 3,
            w, scaleFactor * 2, 0x37);       //SECONDCOLOR
        VWB_BarScaledCoord (WindowX + scaleFactor * 5, WindowY + WindowH - scaleFactor * 3,
            w - scaleFactor * 1, scaleFactor * 1, 0x32);

    }
    VW_UpdateScreen ();
    return (false);
}

void
PreloadGraphics (void)
{
    if (BURGER)
    {
        // The level comes at once on the Super Nintendo.
        if (MACGAME)
            Burger_GetPsyched ();
        if (!screenfaded)
            VW_FadeOut ();
        DrawPlayBorder ();
        VW_UpdateScreen ();
        return;
    }
    if (PROTO == PROTO_MAR12)
    {
        Proto_Preload ();
        return;
    }

    DrawLevel ();
    ClearSplitVWB ();           // set up for double buffering in split screen

    VWB_BarScaledCoord (0, 0, screenWidth, screenHeight - scaleFactor * (STATUSLINES - 1), bordercol);
    LatchDrawPicScaledCoord ((screenWidth-scaleFactor*224)/16,
        (screenHeight-scaleFactor*(STATUSLINES+48))/2, GETPSYCHEDPIC);

    WindowX = (screenWidth - scaleFactor*224)/2;
    WindowY = (screenHeight - scaleFactor*(STATUSLINES+48))/2;
    WindowW = scaleFactor * 28 * 8;
    WindowH = scaleFactor * 48;

    VW_UpdateScreen ();
    VW_FadeIn ();

    PreloadUpdate (10, 10);
    IN_UserInput (70);
    VW_FadeOut ();

    DrawPlayBorder ();
    VW_UpdateScreen ();
}


//==========================================================================

// The high scores of the early versions have other columns and the floor without the episode.
static bool earlyscores (void)
{
    return OLDMENUS && !BURGER && !PC98 && (RULES < 110 || (RULES == 110 && !gamelayout->upload));
}

// The left end of the names
static int scorenames (void)
{
    return !OLDMENUS ? 16 : BURGER ? 44 : earlyscores () ? 60 : 4 * 8;
}

// The columns on the Macintosh and the Super Nintendo are not from the original, they are in the middle of the screen.
enum { BURGERLEVEL = 184, BURGERSCORE = 276 };

/*
==================
=
= DrawHighScores
=
==================
*/

void
DrawHighScores (void)
{
    char buffer[16];
    char *str;
    char buffer1[8];
    word i, w, h;
    HighScore *s;

    if (PROTO)
    {
        const int top = PROTO == PROTO_MAR12 ? 68 : 76;

        CA_CacheGrChunk (HIGHSCORESPIC);
        CA_CacheGrChunk (STARTFONT);
        if (PROTOMARCH)
            VWB_DrawPic (0, 0, HIGHSCORESPIC);
        else
        {
            ClearMScreen ();
            DrawStripes (10);
            VWB_DrawPic (48, 0, HIGHSCORESPIC);
        }
        UNCACHEGRCHUNK (HIGHSCORESPIC);
        fontnumber = 0;
        fontcolor = PROTO == PROTO_MAR12 ? 0 : 15;
        backcolor = PROTO == PROTO_MAR12 ? 15 : 0x29;

        for (i = 0, s = Scores; i < MaxScores; i++, s++)
        {
            PrintY = top + 16 * i;
            PrintX = 60;
            US_Print (s->name);
            for (int column = 0; column < 2; column++)
            {
                intoa (column ? s->score : s->completed, sizeof(buffer), buffer);
                for (str = buffer; *str; str++)
                    *str = *str + (129 - '0');
                USL_MeasureString (buffer, &w, &h);
                PrintX = (column ? 264 : 194) - w;
                if (!column && !PROTOMARCH)
                {
                    PrintX -= 6;
                    snprintf (buffer1, sizeof(buffer1), "E%i/L", s->episode + 1);
                    US_Print (buffer1);
                }
                US_Print (buffer);
            }
        }
        VW_UpdateScreen ();
        return;
    }

    // Apogee asked for the letters next to the best score when somebody called about it.
    const bool wolf = OLDMENUS && !BURGER && !PC98;
    const bool early = earlyscores ();
    const bool code = (PC98 || (wolf && (RULES == 100 || ROTT || (!gamelayout->upload && !gamelayout->goodtimes)))) && HASPIC (C_CODEPIC);

    if (OLDMENUS)
    {
        CA_CacheGrChunk (HIGHSCORESPIC);
        CA_CacheGrChunk (STARTFONT);
        CA_CacheGrChunk (C_LEVELPIC);
        CA_CacheGrChunk (C_SCOREPIC);
        CA_CacheGrChunk (C_NAMEPIC);

        ClearMScreen ();
        DrawStripes (10);

        VWB_DrawPic (48, 0, HIGHSCORESPIC);
        UNCACHEGRCHUNK (HIGHSCORESPIC);

        fontnumber = 0;
        if (gamelayout->gfxmap[C_NAMEPIC] != -1)
        {
            VWB_DrawPic (BURGER ? scorenames () - 4 : scorenames (), BURGER ? 61 : 68, C_NAMEPIC);
            VWB_DrawPic (BURGER ? BURGERLEVEL - 24 : early ? 176 : 20 * 8, BURGER ? 61 : 68, C_LEVELPIC);
            VWB_DrawPic (BURGER ? BURGERSCORE - 44 : 28 * 8, BURGER ? 61 : 68, C_SCOREPIC);
        }
        if (code)
        {
            CA_CacheGrChunk (C_CODEPIC);
            VWB_DrawPic (35 * 8, 68, C_CODEPIC);
        }
    }
    else
    {
        CacheLump (LUMP_BACKDROP);
        ClearMScreen ();
        DrawStripes (10);
        UnCacheLump (LUMP_BACKDROP);

        CacheLump (LUMP_HIGHSCORES);
        CA_CacheGrChunk (STARTFONT + 1);
        VWB_DrawPic (0, 0, HIGHSCORESPIC);

        fontnumber = 1;
    }

    if (OLDMENUS)
    {
        SETFONTCOLOR (15, BORDCOLOR);
    }
    else
    {
        SETFONTCOLOR (HIGHLIGHT, 0x29);
    }

    for (i = 0, s = Scores; i < MaxScores; i++, s++)
    {
        PrintY = 76 + (16 * i);

        //
        // name
        //
        PrintX = scorenames ();
        US_Print (s->name);

        //
        // level
        //
        intoa (s->completed, sizeof(buffer), buffer);
        if (BURGER)
        {
            // The numbers of the status bar
            const bepisode_t &episode = bdata.episodes[SDL_clamp ((int) s->episode, 0, (int) bdata.episodes.size () - 1)];
            const bmapinfo_t &info = episode.maps[SDL_clamp ((int) s->completed - 1, 0, (int) episode.maps.size () - 1)];
            snprintf (buffer, sizeof(buffer), "%d-%d", info.scenario, info.floor);
        }
        if (OLDMENUS)
        {
            for (str = buffer; *str; str++)
                if (*str != '-')
                    *str = *str + (129 - '0');  // Used fixed-width numbers (129...)
            USL_MeasureString (buffer, &w, &h);
            PrintX = BURGER ? BURGERLEVEL - w / 2 : (early ? 24 * 8 : 22 * 8) - w;
        }
        else
        {
            USL_MeasureString (buffer, &w, &h);
            PrintX = 194 - w;
        }

        if (!gamelayout->upload && !gamelayout->spear && !BURGER && !early)
        {
            PrintX -= 6;
            intoa (s->episode + 1, sizeof(buffer1), buffer1);
            US_Print ("E");
            US_Print (buffer1);
            US_Print ("/L");
        }

        if (gamelayout->spear && s->completed == 21 && HASPIC (C_WONSPEARPIC))
        {
            VWB_DrawPic (PrintX + 8, PrintY - 1, C_WONSPEARPIC);
        }
        else
        {
            US_Print (buffer);
        }

        //
        // score
        //
        intoa (s->score, sizeof(buffer), buffer);
        if (OLDMENUS)
        {
            for (str = buffer; *str; str++)
                *str = *str + (129 - '0');  // Used fixed-width numbers (129...)
            USL_MeasureString (buffer, &w, &h);
            PrintX = (BURGER ? BURGERSCORE : (34 * 8) - 8) - w;
        }
        else
        {
            USL_MeasureString (buffer, &w, &h);
            PrintX = 292 - w;
        }
        US_Print (buffer);

        if (code && !i)
        {
            const uint32_t score = (uint32_t) s->score;
            char letters[5] = { 0 };

            for (int j = 0; j < 4; j++)
                letters[j] = (char) ('A' + ((score >> (28 - 8 * j) ^ score >> (24 - 8 * j)) & 15));
            SETFONTCOLOR (0x49, BORDCOLOR);
            PrintX = 35 * 8;
            US_Print (letters);
            SETFONTCOLOR (15, BORDCOLOR);
        }

    }

    VW_UpdateScreen ();

    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_HIGHSCORES);
        fontnumber = 0;
    }
}

//===========================================================================


/*
=======================
=
= CheckHighScore
=
=======================
*/

void
CheckHighScore (int32_t score, word other)
{
    word i, j;
    int n;
    HighScore myscore;

    strcpy (myscore.name, "");
    myscore.score = score;
    myscore.episode = gamestate.episode;
    myscore.completed = other;

    for (i = 0, n = -1; i < MaxScores; i++)
    {
        if ((myscore.score > Scores[i].score)
            || ((myscore.score == Scores[i].score) && (myscore.completed > Scores[i].completed)))
        {
            for (j = MaxScores; --j > i;)
                Scores[j] = Scores[j - 1];
            Scores[i] = myscore;
            n = i;
            break;
        }
    }

    if (PROTO != PROTO_MAR12)
        StartCPMusic (gamelayout->spear ? XAWARD_MUS : PROTO == PROTO_MAR14 ? SALUTE_MUS : ROSTER_MUS);
    DrawHighScores ();

    VW_FadeIn ();

    if (n != -1)
    {
        //
        // got a high score
        //
        PrintY = 76 + (16 * n);
        if (PROTO)
        {
            if (PROTO == PROTO_MAR12)
                PrintY -= 8;
            PrintX = 60;
            backcolor = PROTO == PROTO_MAR12 ? 15 : BORDCOLOR;
            fontcolor = PROTO == PROTO_MAR12 ? 0 : 15;
            US_LineInput (PrintX, PrintY, Scores[n].name, 0, true, MaxHighName, 100);
        }
        else if (OLDMENUS)
        {
            PrintX = scorenames ();
            backcolor = BORDCOLOR;
            fontcolor = 15;
            US_LineInput (PrintX, PrintY, Scores[n].name, 0, true, MaxHighName, 100);
        }
        else
        {
            PrintX = scorenames ();
            fontnumber = 1;
            VWB_Bar (PrintX - 2, PrintY - 2, 145, 15, 0x9c);
            VW_UpdateScreen ();
            backcolor = 0x9c;
            fontcolor = 15;
            US_LineInput (PrintX, PrintY, Scores[n].name, 0, true, MaxHighName, 130);
        }
    }
    else
    {
        IN_ClearKeysDown ();
        IN_UserInput (500);
    }

}
//===========================================================================
