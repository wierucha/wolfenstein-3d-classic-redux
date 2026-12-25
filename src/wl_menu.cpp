////////////////////////////////////////////////////////////////////
//
// WL_MENU.C
// by John Romero (C) 1992 Id Software, Inc.
//
////////////////////////////////////////////////////////////////////

#include <sys/stat.h>
#include <sys/types.h>
#ifdef _WIN32
    #include <io.h>
    #include <direct.h>
#else
    #include <unistd.h>
#endif

#include "wl_def.h"
#include "padglyph.h"
#include <time.h>
#include <string>
#include "port.h"
#include <math.h>

extern int lastgamemusicoffset;
extern int numEpisodesMissing;

//
// PRIVATE PROTOTYPES
//

#define STARTITEM       newgame

// ENDSTRx constants are defined in foreign.h
char endStrings[9][80];

static const char *const wolfendstrings[9] = {
    WOLF_ENDSTR1,
    WOLF_ENDSTR2,
    WOLF_ENDSTR3,
    WOLF_ENDSTR4,
    WOLF_ENDSTR5,
    WOLF_ENDSTR6,
    WOLF_ENDSTR7,
    WOLF_ENDSTR8,
    WOLF_ENDSTR9
};

static const char *const spearendstrings[9] = {
    SPEAR_ENDSTR1,
    SPEAR_ENDSTR2,
    SPEAR_ENDSTR3,
    SPEAR_ENDSTR4,
    SPEAR_ENDSTR5,
    SPEAR_ENDSTR6,
    SPEAR_ENDSTR7,
    SPEAR_ENDSTR8,
    SPEAR_ENDSTR9
};

int CP_Settings (int);
int CP_PadOptions (int);

static int CP_ReadThis (int)
{
    HelpScreens ();
    return 0;
}

static int CP_OrderInfo (int)
{
    OrderingInfo ();
    return 0;
}

CP_itemtype MainMenu[] = {

    {1, STR_NG, CP_NewGame},
    {1, STR_SD, CP_Sound},
    {1, STR_CL, CP_Control},
    {1, STR_LG, CP_LoadGame},
    {0, STR_SG, CP_SaveGame},
    {1, STR_CV, CP_ChangeView},
    {1, "Settings", CP_Settings},
    {1, STR_VS, CP_ViewScores},
    {1, STR_BD, 0},
    {1, STR_QT, 0}
};

CP_itemtype SndMenu[] = {
    {1, STR_NONE, 0},
    {1, STR_PC, 0},
    {1, STR_ALSB, 0},
    {0, "", 0},
    {0, "", 0},
    {1, STR_NONE, 0},
    {0, STR_DISNEY, 0},
    {1, STR_SB, 0},
    {0, "", 0},
    {0, "", 0},
    {1, STR_NONE, 0},
    {1, STR_ALSB, 0}
};

enum { CTL_MOUSEENABLE, CTL_MOUSESENS, CTL_JOYENABLE, CTL_CUSTOMIZE, CTL_CUSTOMIZE2, CTL_PADOPTIONS, CTL_ALWAYSRUN, CTL_CROSSHAIR }; // [FG] extended "Customize" menus, toggle always run

CP_itemtype CtlMenu[] = {
    {0, STR_MOUSEEN, 0},
    {0, STR_SENS, MouseSensitivity},
    {0, STR_JOYEN, 0},
    {1, "Customize Keyboard", CustomControls}, // [FG] extended "Customize" menus
    {1, "Customize Mouse/Pad", Custom2Controls}, // [FG] extended "Customize" menus
    {1, "Controller Options", CP_PadOptions},
    {1, "Always Run", 0}, // [FG] toggle always run
    {1, "Crosshair", 0} // [FG] toggle crosshair
};

CP_itemtype NewEmenu[] = {
    {1, "Episode 1\n" "Escape from Wolfenstein", 0},
    {0, "", 0},
    {3, "Episode 2\n" "Operation: Eisenfaust", 0},
    {0, "", 0},
    {3, "Episode 3\n" "Die, Fuhrer, Die!", 0},
    {0, "", 0},
    {3, "Episode 4\n" "A Dark Secret", 0},
    {0, "", 0},
    {3, "Episode 5\n" "Trail of the Madman", 0},
    {0, "", 0},
    {3, "Episode 6\n" "Confrontation", 0}
};


CP_itemtype NewMenu[] = {
    {1, STR_DADDY, 0},
    {1, STR_HURTME, 0},
    {1, STR_BRINGEM, 0},
    {1, STR_DEATH, 0}
};

CP_itemtype LSMenu[] = {
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {1, "", 0},
    {1, "", 0}
};

CP_itemtype CusMenu[] = {
    {1, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0},
    {1, "", 0}
};

// [FG] extended "Customize" menus
CP_itemtype Cus2Menu[] = {
    {1, "", 0},
    {0, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0},
    {1, "", 0},
    {0, "", 0}
};

// CP_iteminfo struct format: short x, y, amount, curpos, indent;
CP_iteminfo MainItems = { MENU_X, MENU_Y, lengthof(MainMenu), STARTITEM, 24 },
            SndItems  = { SM_X, SM_Y1, lengthof(SndMenu), 0, 52 },
            LSItems   = { LSM_X, LSM_Y, lengthof(LSMenu), 0, 24 },
            CtlItems  = { CTL_X, CTL_Y, lengthof(CtlMenu), -1, 56 },
            CusItems  = { 8, CST_Y + 13 * 2, lengthof(CusMenu), -1, 0},
            Cus2Items = { 8, CST_Y + 13 * 2, lengthof(Cus2Menu), -1, 0}, // [FG] extended "Customize" menus
            NewEitems = { NE_X, NE_Y, lengthof(NewEmenu), 0, 88 },
            NewItems  = { NM_X, NM_Y, lengthof(NewMenu), 2, 24 };

int color_hlite[] = {
    0,                  // DEACTIVE, set in CheckForEpisodes()
    HIGHLIGHT,
    READHCOLOR,
    0x67
};

int color_norml[] = {
    0,                  // DEACTIVE, set in CheckForEpisodes()
    TEXTCOLOR,
    READCOLOR,
    0x6b
};

int EpisodeSelect[6] = { 1 };

// The first builds have no pictures for the titles.
static void DrawTitle (int x, int pic, const char *text)
{
    if (gamelayout->gfxmap[pic] != -1)
    {
        VWB_DrawPic (x, 0, pic);
        return;
    }
    fontnumber = 1;
    SETFONTCOLOR (READHCOLOR, BKGDCOLOR);
    WindowX = 0;
    WindowW = 320;
    PrintY = 5;
    US_CPrint (text);
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
}


static int SaveGamesAvail[10];
static int StartGame;
static int SoundStatus = 1;
static int pickquick;
static boolean padcancel;           // the last cancel came from the pad
static boolean menupadcancel;

enum { MENU_RENAME = -5, MENU_DELETE = -4, MENU_QUICKSAVE = -3, MENU_QUICKLOAD = -2 };
static void DrawQuickHints (int which);
static int lastgameon;
static boolean SettingsItems (const CP_iteminfo *items);
static void MoveSlider (int which, int direction);
static boolean QuickSave (void);
static void EndLSAction (void);
static boolean hidequickhints;     // they would look out from behind the box
void DiskFlopAnim (int x, int y);        // wl_main.cpp
static boolean QuickLoad (void);
static boolean QuickSaveExists (void);
static void DrawLSList (int loadsave);
static int ChooseSaveGame (int loadsave);
static void FillSaveGameNameWithLevel (char *name);
static char SaveGameNames[10][32];
static unsigned SaveGameQuick[10];  // 0 = no quick save, otherwise counts up
static char SaveName[13] = "savegam?.";
char saveextension[5];


////////////////////////////////////////////////////////////////////
//
// INPUT MANAGER SCANCODE TABLES
//
////////////////////////////////////////////////////////////////////

#if 0
static const char *ScanNames[] =      // Scan code names with single chars
{
    "?", "?", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "+", "?", "?",
    "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "[", "]", "|", "?", "A", "S",
    "D", "F", "G", "H", "J", "K", "L", ";", "\"", "?", "?", "?", "Z", "X", "C", "V",
    "B", "N", "M", ",", ".", "/", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?",
    "?", "?", "?", "?", "?", "?", "?", "?", "\xf", "?", "-", "\x15", "5", "\x11", "+", "?",
    "\x13", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?",
    "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?",
    "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?", "?"
};                              // DEBUG - consolidate these
static ScanCode ExtScanCodes[] =        // Scan codes with >1 char names
{
    1, 0xe, 0xf, 0x1d, 0x2a, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e,
    0x3f, 0x40, 0x41, 0x42, 0x43, 0x44, 0x57, 0x59, 0x46, 0x1c, 0x36,
    0x37, 0x38, 0x47, 0x49, 0x4f, 0x51, 0x52, 0x53, 0x45, 0x48,
    0x50, 0x4b, 0x4d, 0x00
};
static const char *ExtScanNames[] =   // Names corresponding to ExtScanCodes
{
    "Esc", "BkSp", "Tab", "Ctrl", "LShft", "Space", "CapsLk", "F1", "F2", "F3", "F4",
    "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12", "ScrlLk", "Enter", "RShft",
    "PrtSc", "Alt", "Home", "PgUp", "End", "PgDn", "Ins", "Del", "NumLk", "Up",
    "Down", "Left", "Right", ""
};

/*#pragma warning 737 9
static byte
                                        *ScanNames[] =          // Scan code names with single chars
                                        {
        "?","?","1","2","3","4","5","6","7","8","9","0","-","+","?","?",
        "Q","W","E","R","T","Y","U","I","O","P","[","]","|","?","A","S",
        "D","F","G","H","J","K","L",";","\"","?","?","?","Z","X","C","V",
        "B","N","M",",",".","/","?","?","?","?","?","?","?","?","?","?",
        "?","?","?","?","?","?","?","?","\xf","?","-","\x15","5","\x11","+","?",
        "\x13","?","?","?","?","?","?","?","?","?","?","?","?","?","?","?",
        "?","?","?","?","?","?","?","?","?","?","?","?","?","?","?","?",
        "?","?","?","?","?","?","?","?","?","?","?","?","?","?","?","?"
                                        };      // DEBUG - consolidate these
static byte ExtScanCodes[] =    // Scan codes with >1 char names
                                        {
        1,0xe,0xf,0x1d,0x2a,0x39,0x3a,0x3b,0x3c,0x3d,0x3e,
        0x3f,0x40,0x41,0x42,0x43,0x44,0x57,0x59,0x46,0x1c,0x36,
        0x37,0x38,0x47,0x49,0x4f,0x51,0x52,0x53,0x45,0x48,
        0x50,0x4b,0x4d,0x00
                                        };
static byte *ExtScanNames[] =   // Names corresponding to ExtScanCodes
                                        {
        "Esc","BkSp","Tab","Ctrl","LShft","Space","CapsLk","F1","F2","F3","F4",
        "F5","F6","F7","F8","F9","F10","F11","F12","ScrlLk","Enter","RShft",
        "PrtSc","Alt","Home","PgUp","End","PgDn","Ins","Del","NumLk","Up",
        "Down","Left","Right",""
                                        };*/

#else
static std::unordered_map<ScanCode, const char *> ScanNames;
void US_SetScanNames()
{
    ScanNames[0] = "None";
    ScanNames[sc_Enter] = "Enter";
    ScanNames[SDLK_UP] = "Up";
    ScanNames[SDLK_DOWN] = "Down";
    ScanNames[SDLK_RIGHT] = "Right";
    ScanNames[SDLK_LEFT] = "Left";
    ScanNames[SDLK_INSERT] = "Ins";
    ScanNames[SDLK_HOME] = "Home";
    ScanNames[SDLK_END] = "End";
    ScanNames[SDLK_PAGEUP] = "PgUp";
    ScanNames[SDLK_PAGEDOWN] = "PgDn";
    ScanNames[SDLK_F1] = "F1";
    ScanNames[SDLK_F2] = "F2";
    ScanNames[SDLK_F3] = "F3";
    ScanNames[SDLK_F4] = "F4";
    ScanNames[SDLK_F5] = "F5";
    ScanNames[SDLK_F6] = "F6";
    ScanNames[SDLK_F7] = "F7";
    ScanNames[SDLK_F8] = "F8";
    ScanNames[SDLK_F9] = "F9";
    ScanNames[SDLK_F10] = "F10";
    ScanNames[SDLK_F11] = "F11";
    ScanNames[SDLK_F12] = "F12";
    ScanNames[SDLK_F13] = "F13";
    ScanNames[SDLK_F14] = "F14";
    ScanNames[SDLK_F15] = "F15";
    ScanNames[SDLK_F16] = "F16";
    ScanNames[SDLK_F17] = "F17";
    ScanNames[SDLK_F18] = "F18";
    ScanNames[SDLK_F19] = "F19";
    ScanNames[SDLK_NUMLOCKCLEAR] = "NumLk";
    ScanNames[SDLK_CAPSLOCK] = "CapsLk";
    ScanNames[SDLK_SCROLLLOCK] = "ScrlLk";
    ScanNames[SDLK_RSHIFT] = "RShft";
    ScanNames[SDLK_LSHIFT] = "LShft";
    ScanNames[SDLK_RCTRL] = "RCtrl";
    ScanNames[SDLK_LCTRL] = "Ctrl";
    ScanNames[SDLK_RALT] = "RAlt";
    ScanNames[SDLK_LALT] = "Alt";
    ScanNames[SDLK_RGUI] = "RMeta";
    ScanNames[SDLK_LGUI] = "LMeta";
    ScanNames[SDLK_PRINTSCREEN] = "PrtSc";
    ScanNames[sc_BackSpace] = "BkSp";
    ScanNames[sc_Tab] = "Tab";
    ScanNames[sc_Return] = "Return";
    ScanNames[SDLK_PAUSE] = "Pause";
    ScanNames[sc_Escape] = "Esc";
    ScanNames[sc_Space] = "Space";
    ScanNames[SDLK_EXCLAIM] = "!";
    ScanNames[SDLK_DBLAPOSTROPHE] = "\"";
    ScanNames[SDLK_HASH] = "#";
    ScanNames[SDLK_DOLLAR] = "$";
    ScanNames[SDLK_QUESTION] = "?";
    ScanNames[SDLK_AMPERSAND] = "&";
    ScanNames[SDLK_APOSTROPHE] = "'";
    ScanNames[SDLK_LEFTPAREN] = "(";
    ScanNames[SDLK_RIGHTPAREN] = ")";
    ScanNames[SDLK_ASTERISK] = "*";
    ScanNames[SDLK_PLUS] = "+";
    ScanNames[SDLK_COMMA] = ",";
    ScanNames[SDLK_MINUS] = "-";
    ScanNames[SDLK_PERIOD] = ".";
    ScanNames[SDLK_SLASH] = "/";
    ScanNames[SDLK_0] = "0";
    ScanNames[SDLK_1] = "1";
    ScanNames[SDLK_2] = "2";
    ScanNames[SDLK_3] = "3";
    ScanNames[SDLK_4] = "4";
    ScanNames[SDLK_5] = "5";
    ScanNames[SDLK_6] = "6";
    ScanNames[SDLK_7] = "7";
    ScanNames[SDLK_8] = "8";
    ScanNames[SDLK_9] = "9";
    ScanNames[SDLK_COLON] = ":";
    ScanNames[SDLK_SEMICOLON] = ";";
    ScanNames[SDLK_LESS] = "<";
    ScanNames[SDLK_EQUALS] = "=";
    ScanNames[SDLK_GREATER] = ">";
    ScanNames[SDLK_AT] = "@";
    ScanNames[SDLK_A] = "A";
    ScanNames[SDLK_B] = "B";
    ScanNames[SDLK_C] = "C";
    ScanNames[SDLK_D] = "D";
    ScanNames[SDLK_E] = "E";
    ScanNames[SDLK_F] = "F";
    ScanNames[SDLK_G] = "G";
    ScanNames[SDLK_H] = "H";
    ScanNames[SDLK_I] = "I";
    ScanNames[SDLK_J] = "J";
    ScanNames[SDLK_K] = "K";
    ScanNames[SDLK_L] = "L";
    ScanNames[SDLK_M] = "M";
    ScanNames[SDLK_N] = "N";
    ScanNames[SDLK_O] = "O";
    ScanNames[SDLK_P] = "P";
    ScanNames[SDLK_Q] = "Q";
    ScanNames[SDLK_R] = "R";
    ScanNames[SDLK_S] = "S";
    ScanNames[SDLK_T] = "T";
    ScanNames[SDLK_U] = "U";
    ScanNames[SDLK_V] = "V";
    ScanNames[SDLK_W] = "W";
    ScanNames[SDLK_X] = "X";
    ScanNames[SDLK_Y] = "Y";
    ScanNames[SDLK_Z] = "Z";
    ScanNames[SDLK_LEFTBRACKET] = "[";
    ScanNames[SDLK_BACKSLASH] = "\\";
    ScanNames[SDLK_RIGHTBRACKET] = "]";
    ScanNames[KEYD_MWHEELUP] = "MWUP";
    ScanNames[KEYD_MWHEELDOWN] = "MWDN";
}

#endif

bool menuactive; // [FG] true if menu is active

////////////////////////////////////////////////////////////////////
//
// Wolfenstein Control Panel!  Ta Da!
//
////////////////////////////////////////////////////////////////////
void
US_ControlPanel (ScanCode scancode)
{
    int which;

    if (ingame)
    {
        // The early builds have other keys, the first ones no quick saves.
        if (PROTOMARCH && (scancode == sc_F7 || scancode == sc_F8 || scancode == sc_F10))
            return;
        if (PROTO)
            scancode = scancode == sc_F9 ? sc_F10 : scancode == sc_F7 ? sc_F8 : scancode == sc_F8 ? sc_F9 : scancode;
        if (CP_CheckQuick (scancode))
            return;
        lastgamemusicoffset = StartCPMusic (MENUSONG);
    }
    else
        StartCPMusic (MENUSONG);
    SetupControlPanel ();

    //
    // F-KEYS FROM WITHIN GAME
    //
    switch (scancode)
    {
        case sc_F1:
            if (HaveHelpText ())
                HelpScreens ();             // like the Apogee versions
            else
                BossKey ();
            goto finishup;

        case sc_F2:
            CP_SaveGame (0);
            goto finishup;

        case sc_F3:
            CP_LoadGame (0);
            goto finishup;

        case sc_F4:
            CP_Sound (0);
            goto finishup;

        case sc_F5:
            CP_ChangeView (0);
            goto finishup;

        case sc_F6:
            CP_Control (0);
            goto finishup;

        finishup:
            CleanupControlPanel ();
            if (gamelayout->spear)
            {
                UnCacheLump (LUMP_OPTIONS);
            }
            return;
    }

    if (gamelayout->spear)
    {
        CacheLump (LUMP_OPTIONS);
    }

    DrawMainMenu ();
    MenuFadeIn ();
    StartGame = 0;

    //
    // MAIN MENU LOOP
    //
    // The button that opened the menu must not close it again.
    WaitKeyUp ();
    do
    {
        which = HandleMenu (&MainItems, &MainMenu[0], DrawQuickHints);

        if (gamelayout->spear && !gamelayout->spear_demo)
        {
            IN_ProcessEvents();

            //
            // EASTER EGG FOR SPEAR OF DESTINY!
            //
            if (Keyboard[sc_I] && Keyboard[sc_D])
            {
                VW_FadeOut ();
                StartCPMusic (XJAZNAZI_MUS);
                UnCacheLump (LUMP_OPTIONS);
                UnCacheLump (LUMP_BACKDROP);
                ClearMemory ();


                CA_CacheGrChunk (IDGUYS1PIC);
                VWB_DrawPic (0, 0, IDGUYS1PIC);
                UNCACHEGRCHUNK (IDGUYS1PIC);

                CA_CacheGrChunk (IDGUYS2PIC);
                VWB_DrawPic (0, 80, IDGUYS2PIC);
                UNCACHEGRCHUNK (IDGUYS2PIC);

                VW_UpdateScreen ();

                SDL_Color pal[256];
                CA_CacheGrChunk (IDGUYSPALETTE);
                VL_ConvertPalette(grsegs[IDGUYSPALETTE], pal, 256);
                VL_FadeIn (0, 255, pal, 30);
                UNCACHEGRCHUNK (IDGUYSPALETTE);

                while (Keyboard[sc_I] || Keyboard[sc_D])
                    IN_WaitAndProcessEvents();
                IN_ClearKeysDown ();
                IN_Ack ();

                VW_FadeOut ();

                CacheLump (LUMP_BACKDROP);
                CacheLump (LUMP_OPTIONS);
                DrawMainMenu ();
                StartCPMusic (MENUSONG);
                MenuFadeIn ();
            }
        }

        switch (which)
        {
            case viewscores:
                if (MainMenu[viewscores].routine == NULL)
                {
                    if (CP_EndGame (0))
                        StartGame = 1;
                }
                else
                {
                    DrawMainMenu();
                    MenuFadeIn ();
                }
                break;

            case backtodemo:
                StartGame = 1;
                if (!ingame)
                    StartCPMusic (INTROSONG);
                VL_FadeOut (0, 255, 0, 0, 0, 10);
                break;

            case -1:
                // B or Start on the pad return to a running game.
                if (ingame && menupadcancel)
                {
                    StartGame = 1;
                    VL_FadeOut (0, 255, 0, 0, 0, 10);
                    break;
                }
                CP_Quit (0);
                break;

            case MENU_QUICKSAVE:
                if (QuickSave ())
                {
                    StartGame = 1;
                    VL_FadeOut (0, 255, 0, 0, 0, 10);
                }
                else
                    DrawMainMenu ();
                break;

            case MENU_QUICKLOAD:
                if (QuickLoad ())
                {
                    StartGame = 1;
                    MenuFadeOut ();
                }
                else
                    DrawMainMenu ();
                break;

            case quit:
                CP_Quit (0);
                break;

            default:
                if (!StartGame)
                {
                    DrawMainMenu ();
                    MenuFadeIn ();
                }
        }

        //
        // "EXIT OPTIONS" OR "NEW GAME" EXITS
        //
    }
    while (!StartGame);

    //
    // DEALLOCATE EVERYTHING
    //
    CleanupControlPanel ();

    //
    // CHANGE MAINMENU ITEM
    //
    if (startgame || loadedgame)
        EnableEndGameMenuItem();

    // RETURN/START GAME EXECUTION

    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_OPTIONS);
    }
}

// The item is View Scores between the games and End Game in a game.
void ResetScoresMenuItem()
{
    if (PROTO)
        return;
    strcpy (MainMenu[viewscores].string, STR_VS);
    MainMenu[viewscores].routine = CP_ViewScores;
}

void EnableEndGameMenuItem()
{
    if (HaveHelpText ())
        MainMenu[displaymenu].active = 1;
    if (PROTO)
        return;                 // Ordering Info stays there
    MainMenu[viewscores].routine = NULL;
    strcpy (MainMenu[viewscores].string, STR_EG);
}

////////////////////////
//
// DRAW MAIN MENU SCREEN
//
void
DrawMainMenu (void)
{
    ClearMScreen ();

    VWB_DrawPic (112, 184, C_MOUSELBACKPIC);
    if (PROTOMARCH)
    {
        VWB_Bar (0, 10, 320, 22, BLACK);
        VWB_Hlin (0, 319, 33, 0);
    }
    else
        DrawStripes (10);
    VWB_DrawPic (84, 0, C_OPTIONSPIC);

    DrawWindow (MENU_X - 8, MENU_Y - 3, MENU_W, MENU_H, BKGDCOLOR);

    //
    // CHANGE "GAME" AND "DEMO"
    //
    if (ingame)
    {
        strcpy (&MainMenu[backtodemo].string[8], STR_GAME);
        MainMenu[backtodemo].active = 2;
        MainItems.curpos = backtodemo;
    }
    else
    {
        strcpy (&MainMenu[backtodemo].string[8], STR_DEMO);
        MainMenu[backtodemo].active = 1;
    }

    DrawMenu (&MainItems, &MainMenu[0]);
    DrawQuickHints (MainItems.curpos);
    VW_UpdateScreen ();
}


////////////////////////////////////////////////////////////////////
//
// BOSS KEY
//
////////////////////////////////////////////////////////////////////
void
BossKey (void)
{
    const char *prompt[] = {"C:\\>", "C:\\>_"};
    int i = 0;

    int lastoffs = StopMusic();
    int32_t lastBlinkTime = GetTimeCount();

    // [FG] instant fade-in to cleared screen
    VWB_Bar(0, 0, 320, 200, 0);
    VL_FadeIn(0, 255, gamepal, 1);

    fontnumber = 0;
    SETFONTCOLOR(15, 0);

    do
    {
        // [FG] clear screen
        VWB_Bar (0, 0, 320, 200, 0);

        // [FG] print DOS prompt line with blinking cursor
        if ((int32_t)GetTimeCount() - lastBlinkTime > 20)
        {
            lastBlinkTime = GetTimeCount();
            i ^= 1;
        }
        PrintX = PrintY = 0;
        US_Print(prompt[i]);

        VW_UpdateScreen();
        TicDelay(20);
    } while (!(IN_KeyDown(sc_Escape) || IN_KeyDown(sc_Control) || IN_KeyDown(sc_Alt)));

    IN_ClearKeysDown ();

    ContinueMusic(lastoffs);
}


////////////////////////////////////////////////////////////////////
//
// CHECK QUICK-KEYS & QUIT (WHILE IN A GAME)
//
////////////////////////////////////////////////////////////////////
int
CP_CheckQuick (ScanCode scancode)
{
    switch (scancode)
    {
        //
        // END GAME
        //
        case sc_F7:
            CA_CacheGrChunk (STARTFONT + 1);

            WindowH = 160;
            if (Confirm (ENDGAMESTR))
            {
                playstate = ex_died;
                killerobj = NULL;
                pickquick = gamestate.lives = 0;
            }

            WindowH = 200;
            fontnumber = 0;
            MainMenu[savegame].active = 0;
            return 1;

        //
        // QUICKSAVE
        //
        case sc_F8:
            if (SaveGamesAvail[LSItems.curpos] && pickquick)
            {
                CA_CacheGrChunk (STARTFONT + 1);
                fontnumber = 1;
                DrawLSAction (1);
                CP_SaveGame (1);
                EndLSAction ();
                fontnumber = 0;
            }
            else
            {
                if (!gamelayout->spear)
                {
                    CA_CacheGrChunk (STARTFONT + 1);
                    CA_CacheGrChunk (C_CURSOR1PIC);
                    CA_CacheGrChunk (C_CURSOR2PIC);
                    CA_CacheGrChunk (C_DISKLOADING1PIC);
                    CA_CacheGrChunk (C_DISKLOADING2PIC);
                    CA_CacheGrChunk (C_SAVEGAMEPIC);
                    CA_CacheGrChunk (C_MOUSELBACKPIC);
                }
                else
                {
                    CacheLump (LUMP_BACKDROP);
                    CA_CacheGrChunk (C_CURSOR1PIC);
                }

                VW_FadeOut ();
                if(screenHeight % 200 != 0)
                    VL_ClearScreen(0);

                lastgamemusicoffset = StartCPMusic (MENUSONG);
                pickquick = CP_SaveGame (0);

                SETFONTCOLOR (0, 15);
                IN_ClearKeysDown ();
                VW_FadeOut();
                if(viewsize != 21)
                    DrawPlayScreen ();

                if (!startgame && !loadedgame)
                    ContinueMusic (lastgamemusicoffset);

                if (loadedgame)
                    playstate = ex_abort;
                lasttimecount = GetTimeCount ();

                if (!gamelayout->spear)
                {
                    UNCACHEGRCHUNK (C_CURSOR1PIC);
                    UNCACHEGRCHUNK (C_CURSOR2PIC);
                    UNCACHEGRCHUNK (C_DISKLOADING1PIC);
                    UNCACHEGRCHUNK (C_DISKLOADING2PIC);
                    UNCACHEGRCHUNK (C_SAVEGAMEPIC);
                    UNCACHEGRCHUNK (C_MOUSELBACKPIC);
                }
                else
                {
                    UnCacheLump (LUMP_BACKDROP);
                }
            }
            return 1;

        //
        // QUICKLOAD
        //
        case sc_F9:
            if (SaveGamesAvail[LSItems.curpos] && pickquick)
            {
                char string[100] = STR_LGC;


                CA_CacheGrChunk (STARTFONT + 1);
                fontnumber = 1;

                strcat (string, SaveGameNames[LSItems.curpos]);
                strcat (string, "\"?");

                if (Confirm (string))
                    CP_LoadGame (1);

                fontnumber = 0;
            }
            else
            {
                if (!gamelayout->spear)
                {
                    CA_CacheGrChunk (STARTFONT + 1);
                    CA_CacheGrChunk (C_CURSOR1PIC);
                    CA_CacheGrChunk (C_CURSOR2PIC);
                    CA_CacheGrChunk (C_DISKLOADING1PIC);
                    CA_CacheGrChunk (C_DISKLOADING2PIC);
                    CA_CacheGrChunk (C_LOADGAMEPIC);
                    CA_CacheGrChunk (C_MOUSELBACKPIC);
                }
                else
                {
                    CA_CacheGrChunk (C_CURSOR1PIC);
                    CacheLump (LUMP_BACKDROP);
                }

                VW_FadeOut ();
                if(screenHeight % 200 != 0)
                    VL_ClearScreen(0);

                lastgamemusicoffset = StartCPMusic (MENUSONG);
                pickquick = CP_LoadGame (0);    // loads lastgamemusicoffs

                SETFONTCOLOR (0, 15);
                IN_ClearKeysDown ();
                VW_FadeOut();
                if(viewsize != 21)
                    DrawPlayScreen ();

                if (!startgame && !loadedgame)
                    ContinueMusic (lastgamemusicoffset);

                if (loadedgame)
                    playstate = ex_abort;

                lasttimecount = GetTimeCount ();

                if (!gamelayout->spear)
                {
                    UNCACHEGRCHUNK (C_CURSOR1PIC);
                    UNCACHEGRCHUNK (C_CURSOR2PIC);
                    UNCACHEGRCHUNK (C_DISKLOADING1PIC);
                    UNCACHEGRCHUNK (C_DISKLOADING2PIC);
                    UNCACHEGRCHUNK (C_LOADGAMEPIC);
                    UNCACHEGRCHUNK (C_MOUSELBACKPIC);
                }
                else
                {
                    UnCacheLump (LUMP_BACKDROP);
                }
            }
            return 1;

        //
        // QUIT
        //
        case sc_F10:
            CA_CacheGrChunk (STARTFONT + 1);

            WindowX = WindowY = 0;
            WindowW = 320;
            WindowH = 160;
            if (Confirm (endStrings[US_RndT () & (0x7 + (US_RndT () & 1))]))
            {
                VW_UpdateScreen ();
                SD_MusicOff ();
                SD_StopSound ();
                MenuFadeOut ();

                Quit (NULL);
            }

            DrawPlayBorder ();
            WindowH = 200;
            fontnumber = 0;
            return 1;
    }

    return 0;
}


////////////////////////////////////////////////////////////////////
//
// END THE CURRENT GAME
//
////////////////////////////////////////////////////////////////////
int
CP_EndGame (int)
{
    int res;
    res = Confirm (ENDGAMESTR);
    DrawMainMenu();
    if(!res) return 0;

    pickquick = gamestate.lives = 0;
    playstate = ex_died;
    killerobj = NULL;

    MainMenu[savegame].active = 0;
    ResetScoresMenuItem ();

    return 1;
}


////////////////////////////////////////////////////////////////////
//
// VIEW THE HIGH SCORES
//
////////////////////////////////////////////////////////////////////
int
CP_ViewScores (int)
{
    fontnumber = 0;

    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_OPTIONS);
        StartCPMusic (XAWARD_MUS);
    }
    else
    {
        StartCPMusic (ROSTER_MUS);
    }

    DrawHighScores ();
    VW_UpdateScreen ();
    MenuFadeIn ();
    fontnumber = 1;

    IN_Ack ();

    StartCPMusic (MENUSONG);
    MenuFadeOut ();

    if (gamelayout->spear)
    {
        CacheLump (LUMP_BACKDROP);
        CacheLump (LUMP_OPTIONS);
    }
    return 0;
}


////////////////////////////////////////////////////////////////////
//
// START A NEW GAME
//
////////////////////////////////////////////////////////////////////

// The missions of Spear of Destiny, only the ones that are there. The pictures need four lines each.
#define MISSIONLINES 4
static CP_iteminfo MissionItems = { NE_X, NE_Y + 2, 0, 0, 108 };
static CP_itemtype MissionMenu[2 * MISSIONLINES + 1];
static int MissionNumbers[3];

// Returns the number of the mission or 0
static int
ChooseMission (void)
{
    static int count;
    int which;

    if (!count)
    {
        for (int i = 1; i <= 3; i++)
            if (Mission_Available (i))
            {
                CP_itemtype &item = MissionMenu[count * MISSIONLINES];

                item.active = 1;
                snprintf (item.string, sizeof(item.string), "Mission %d\n%s", i, Mission_Name (i));
                if (i == mission)
                    MissionItems.curpos = count * MISSIONLINES;
                MissionNumbers[count++] = i;
            }
        MissionItems.amount = (count - 1) * MISSIONLINES + 1;
    }

    ClearMScreen ();
    VWB_DrawPic (112, 184, C_MOUSELBACKPIC);
    DrawWindow (NE_X - 4, NE_Y - 4, NE_W + 8, NE_H + 8, BKGDCOLOR);
    SETFONTCOLOR (READHCOLOR, BKGDCOLOR);
    PrintY = 2;
    WindowX = 0;
    US_CPrint ("Which mission to play?");

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    DrawMenu (&MissionItems, &MissionMenu[0]);
    for (int i = 0; i < count; i++)
        Mission_DrawPicture (MissionNumbers[i], NE_X + 32, NE_Y + 2 + i * MISSIONLINES * 13);
    VW_UpdateScreen ();
    MenuFadeIn ();
    WaitKeyUp ();

    which = HandleMenu (&MissionItems, &MissionMenu[0], NULL);
    if (which >= 0)
        ShootSnd ();
    MenuFadeOut ();
    return which < 0 ? 0 : MissionNumbers[which / MISSIONLINES];
}

int
CP_NewGame (int)
{
    int which, episode, chosenmission = mission;

    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_OPTIONS);
    }


  firstpart:

    if (PROTOMARCH)
    {
        // One episode only and no baby mode
        DrawNewGame ();
        which = HandleMenu (&NewItems, &NewMenu[1], DrawNewGameDiff);
        if (which >= 0 && (!ingame || Confirm (CURGAME)))
        {
            ShootSnd ();
            NewGame (gd_easy + which, 0);
            StartGame = 1;
            pickquick = 0;
        }
        MenuFadeOut ();
        return 0;
    }

    if (!gamelayout->spear)
    {
        DrawNewEpisode ();
        do
        {
            which = HandleMenu (&NewEitems, &NewEmenu[0], NULL);
            switch (which)
            {
                case -1:
                    MenuFadeOut ();
                    return 0;

                default:
                    if (!EpisodeSelect[which / 2])
                    {
                        SD_PlaySound (NOWAYSND);
                        Message ("Your version of the game\n"
                                 "does not have this episode.");
                        IN_ClearKeysDown ();
                        IN_Ack ();
                        DrawNewEpisode ();
                        which = 0;
                    }
                    else
                    {
                        episode = which / 2;
                        which = 1;
                    }
                    break;
            }

        }
        while (!which);

        ShootSnd ();

        //
        // ALREADY IN A GAME?
        //
        if (ingame)
            if (!Confirm (CURGAME))
            {
                MenuFadeOut ();
                return 0;
            }

        MenuFadeOut ();
    }
    else
    {
        episode = 0;

        if (Mission_Count () > 1)
        {
            chosenmission = ChooseMission ();
            if (!chosenmission)
            {
                CacheLump (LUMP_OPTIONS);
                return 0;
            }
        }

        //
        // ALREADY IN A GAME?
        //
        CacheLump (LUMP_NEWGAME);
        DrawNewGame ();
        if (ingame)
            if (!Confirm (CURGAME))
            {
                MenuFadeOut ();
                UnCacheLump (LUMP_NEWGAME);
                CacheLump (LUMP_OPTIONS);
                return 0;
            }
    }

    DrawNewGame ();
    which = HandleMenu (&NewItems, &NewMenu[0], DrawNewGameDiff);
    if (which < 0)
    {
        MenuFadeOut ();
        if (!gamelayout->spear)
        {
            goto firstpart;
        }

        UnCacheLump (LUMP_NEWGAME);
        if (Mission_Count () > 1)
            goto firstpart;
        CacheLump (LUMP_OPTIONS);
        return 0;
    }

    ShootSnd ();
    if (chosenmission != mission)
    {
        SD_WaitSoundDone ();
        Mission_Switch (chosenmission);
    }
    NewGame (which, episode);
    StartGame = 1;
    MenuFadeOut ();

    pickquick = 0;

    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_NEWGAME);
        CacheLump (LUMP_OPTIONS);
    }

    return 0;
}


/////////////////////
//
// DRAW NEW EPISODE MENU
//
void
DrawNewEpisode (void)
{
    int i;

    ClearMScreen ();
    VWB_DrawPic (112, 184, C_MOUSELBACKPIC);

    DrawWindow (NE_X - 4, NE_Y - 4, NE_W + 8, NE_H + 8, BKGDCOLOR);
    SETFONTCOLOR (READHCOLOR, BKGDCOLOR);
    PrintY = 2;
    WindowX = 0;
    US_CPrint ("Which episode to play?");

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    DrawMenu (&NewEitems, &NewEmenu[0]);

    for (i = 0; i < 6; i++)
        VWB_DrawPic (NE_X + 32, NE_Y + i * 26, C_EPISODE1PIC + i);

    VW_UpdateScreen ();
    MenuFadeIn ();
    WaitKeyUp ();
}

/////////////////////
//
// DRAW NEW GAME MENU
//
void
DrawNewGame (void)
{
    ClearMScreen ();
    VWB_DrawPic (112, 184, C_MOUSELBACKPIC);

    SETFONTCOLOR (READHCOLOR, BKGDCOLOR);
    PrintX = NM_X + 20;
    PrintY = NM_Y - 32;

    if (PROTO)
    {
        DrawWindow (NM_X + 15, NM_Y - 50, NM_W - 40, 23, BKGDCOLOR);
        SETFONTCOLOR (HIGHLIGHT, BKGDCOLOR);
        PrintX = NM_X + 20;
        PrintY = NM_Y - 45;
        US_Print ("How tough are you?");
    }
    else if (!gamelayout->spear)
    {
        US_Print ("How tough are you?");
    }
    else
    {
        VWB_DrawPic (PrintX, PrintY, C_HOWTOUGHPIC);
    }

    DrawWindow (NM_X - 5, NM_Y - 10, NM_W, PROTOMARCH ? 13 * 4 + 2 : NM_H, BKGDCOLOR);

    DrawMenu (&NewItems, &NewMenu[PROTOMARCH ? 1 : 0]);
    DrawNewGameDiff (NewItems.curpos);
    VW_UpdateScreen ();
    MenuFadeIn ();
    WaitKeyUp ();
}


////////////////////////
//
// DRAW NEW GAME GRAPHIC
//
void
DrawNewGameDiff (int w)
{
    if (PROTOMARCH)
        VWB_DrawPic (NM_X + 165, NM_Y - 7, w + C_EASYPIC);
    else
        VWB_DrawPic (NM_X + 185, NM_Y + 7, w + C_BABYMODEPIC);
}


////////////////////////////////////////////////////////////////////
//
// HANDLE SOUND MENU
//
////////////////////////////////////////////////////////////////////
int
CP_Sound (int)
{
    int which;


    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_OPTIONS);
        CacheLump (LUMP_SOUND);
    }

    DrawSoundMenu ();
    MenuFadeIn ();
    WaitKeyUp ();

    do
    {
        which = HandleMenu (&SndItems, &SndMenu[0], NULL);
        //
        // HANDLE MENU CHOICES
        //
        switch (which)
        {
                //
                // SOUND EFFECTS
                //
            case 0:
                if (SoundMode != sdm_Off)
                {
                    SD_WaitSoundDone ();
                    SD_SetSoundMode (sdm_Off);
                    DrawSoundMenu ();
                }
                break;
            case 1:
                if (SoundMode != sdm_PC)
                {
                    SD_WaitSoundDone ();
                    SD_SetSoundMode (sdm_PC);
                    CA_LoadAllSounds ();
                    DrawSoundMenu ();
                    ShootSnd ();
                }
                break;
            case 2:
                if (SoundMode != sdm_AdLib)
                {
                    SD_WaitSoundDone ();
                    SD_SetSoundMode (sdm_AdLib);
                    CA_LoadAllSounds ();
                    DrawSoundMenu ();
                    ShootSnd ();
                }
                break;

                //
                // DIGITIZED SOUND
                //
            case 5:
                if (DigiMode != sds_Off)
                {
                    SD_SetDigiDevice (sds_Off);
                    DrawSoundMenu ();
                }
                break;
            case 6:
/*                if (DigiMode != sds_SoundSource)
                {
                    SD_SetDigiDevice (sds_SoundSource);
                    DrawSoundMenu ();
                    ShootSnd ();
                }*/
                break;
            case 7:
                if (DigiMode != sds_SoundBlaster)
                {
                    SD_SetDigiDevice (sds_SoundBlaster);
                    DrawSoundMenu ();
                    ShootSnd ();
                }
                break;

                //
                // MUSIC
                //
            case 10:
                if (MusicMode != smm_Off)
                {
                    SD_SetMusicMode (smm_Off);
                    DrawSoundMenu ();
                    ShootSnd ();
                }
                break;
            case 11:
                if (MusicMode != smm_AdLib)
                {
                    SD_SetMusicMode (smm_AdLib);
                    DrawSoundMenu ();
                    ShootSnd ();
                    StartCPMusic (MENUSONG);
                }
                break;
        }
    }
    while (which >= 0);

    MenuFadeOut ();

    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_SOUND);
        CacheLump (LUMP_OPTIONS);
    }
    return 0;
}


//////////////////////
//
// DRAW THE SOUND MENU
//
void
DrawSoundMenu (void)
{
    int i, on;


    //
    // DRAW SOUND MENU
    //
    ClearMScreen ();
    VWB_DrawPic (112, 184, C_MOUSELBACKPIC);

    DrawWindow (SM_X - 8, SM_Y1 - 3, SM_W, SM_H1, BKGDCOLOR);
    DrawWindow (SM_X - 8, SM_Y2 - 3, SM_W, SM_H2, BKGDCOLOR);
    DrawWindow (SM_X - 8, SM_Y3 - 3, SM_W, SM_H3, BKGDCOLOR);

    //
    // IF NO ADLIB, NON-CHOOSENESS!
    //
    if (!AdLibPresent && !SoundBlasterPresent)
    {
        SndMenu[2].active = SndMenu[10].active = SndMenu[11].active = 0;
    }

    if (!SoundBlasterPresent)
        SndMenu[7].active = 0;

    if (!SoundBlasterPresent)
        SndMenu[5].active = 0;

    DrawMenu (&SndItems, &SndMenu[0]);
    VWB_DrawPic (100, SM_Y1 - 20, C_FXTITLEPIC);
    VWB_DrawPic (100, SM_Y2 - 20, C_DIGITITLEPIC);
    VWB_DrawPic (100, SM_Y3 - 20, C_MUSICTITLEPIC);

    for (i = 0; i < SndItems.amount; i++)
        if (SndMenu[i].string[0])
        {
            //
            // DRAW SELECTED/NOT SELECTED GRAPHIC BUTTONS
            //
            on = 0;
            switch (i)
            {
                    //
                    // SOUND EFFECTS
                    //
                case 0:
                    if (SoundMode == sdm_Off)
                        on = 1;
                    break;
                case 1:
                    if (SoundMode == sdm_PC)
                        on = 1;
                    break;
                case 2:
                    if (SoundMode == sdm_AdLib)
                        on = 1;
                    break;

                    //
                    // DIGITIZED SOUND
                    //
                case 5:
                    if (DigiMode == sds_Off)
                        on = 1;
                    break;
                case 6:
//                    if (DigiMode == sds_SoundSource)
//                        on = 1;
                    break;
                case 7:
                    if (DigiMode == sds_SoundBlaster)
                        on = 1;
                    break;

                    //
                    // MUSIC
                    //
                case 10:
                    if (MusicMode == smm_Off)
                        on = 1;
                    break;
                case 11:
                    if (MusicMode == smm_AdLib)
                        on = 1;
                    break;
            }

            if (on)
                VWB_DrawPic (SM_X + 24, SM_Y1 + i * 13 + 2, C_SELECTEDPIC);
            else
                VWB_DrawPic (SM_X + 24, SM_Y1 + i * 13 + 2, C_NOTSELECTEDPIC);
        }

    DrawMenuGun (&SndItems);
    VW_UpdateScreen ();
}


//
// DRAW LOAD/SAVE IN PROGRESS
//
static Uint64 lsactionstart;

void
DrawLSAction (int which)
{
#define LSA_X   96
#define LSA_Y   80
#define LSA_W   130
#define LSA_H   42

    CA_CacheGrChunk (STARTFONT + 1);
    CA_CacheGrChunk (C_DISKLOADING1PIC);
    CA_CacheGrChunk (C_DISKLOADING2PIC);
    DrawWindow (LSA_X, LSA_Y, LSA_W, LSA_H, TEXTCOLOR);
    DrawOutline (LSA_X, LSA_Y, LSA_W, LSA_H, 0, HIGHLIGHT);
    VWB_DrawPic (LSA_X + 8, LSA_Y + 5, C_DISKLOADING1PIC);

    fontnumber = 1;
    SETFONTCOLOR (0, TEXTCOLOR);
    PrintX = LSA_X + 46;
    PrintY = LSA_Y + 13;

    if (!which)
        US_Print (STR_LOADING "...");
    else
        US_Print (STR_SAVING "...");

    VW_UpdateScreen ();
    lsactionstart = SDL_GetTicks ();
}

// Saving and loading takes no time any more, so the disk goes on for a moment
static void
EndLSAction (void)
{
    while (SDL_GetTicks () - lsactionstart < 700)
    {
        DiskFlopAnim (LSA_X + 8, LSA_Y + 5);
        SDL_PumpEvents ();
        SDL_Delay (10);
    }
}


////////////////////////////////////////////////////////////////////
//
// LOAD SAVED GAMES
//
////////////////////////////////////////////////////////////////////
int
CP_LoadGame (int quick)
{
    FILE *file;
    int which, exit = 0;
    char name[13];
    char loadpath[300];

    strcpy (name, SaveName);

    //
    // QUICKLOAD?
    //
    if (quick)
    {
        which = LSItems.curpos;

        if (SaveGamesAvail[which])
        {
            name[7] = which + '0';

            if(configdir[0])
                snprintf(loadpath, sizeof(loadpath), "%s/%s", configdir, name);
            else
                strcpy(loadpath, name);

            file = fopen (loadpath, "rb");
            fseek (file, 32, SEEK_SET);
            loadedgame = true;
            DrawPlayBorder ();              // over the question
            ThreeDRefresh ();
            DrawLSAction (0);
            LoadTheGame (file, LSA_X + 8, LSA_Y + 5);
            EndLSAction ();
            loadedgame = false;
            fclose (file);

            DrawFace ();
            DrawHealth ();
            DrawLives ();
            DrawLevel ();
            DrawAmmo ();
            DrawKeys ();
            DrawWeapon ();
            DrawScore ();
            ContinueMusic (lastgamemusicoffset);
            return 1;
        }
    }


    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_OPTIONS);
        CacheLump (LUMP_LOADSAVE);
    }

    DrawLoadSaveScreen (0);

    do
    {
        which = ChooseSaveGame (0);
        if (which >= 0 && SaveGamesAvail[which])
        {
            ShootSnd ();
            name[7] = which + '0';

            if(configdir[0])
                snprintf(loadpath, sizeof(loadpath), "%s/%s", configdir, name);
            else
                strcpy(loadpath, name);

            file = fopen (loadpath, "rb");
            fseek (file, 32, SEEK_SET);

            DrawLSAction (0);
            loadedgame = true;

            LoadTheGame (file, LSA_X + 8, LSA_Y + 5);
            EndLSAction ();
            fclose (file);

            StartGame = 1;
            ShootSnd ();

            exit = 1;
            break;
        }

    }
    while (which >= 0);

    MenuFadeOut ();

    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_LOADSAVE);
        CacheLump (LUMP_OPTIONS);
    }

    return exit;
}


///////////////////////////////////
//
// HIGHLIGHT CURRENT SELECTED ENTRY
//
void
TrackWhichGame (int w)
{
    PrintLSEntry (lastgameon, TEXTCOLOR);
    PrintLSEntry (w, HIGHLIGHT);

    lastgameon = w;
}


////////////////////////////
//
// DRAW THE LOAD/SAVE SCREEN
//
static void
DrawLSList (int loadsave)
{
#define DISKX   100
#define DISKY   0

    int i;


    ClearMScreen ();
    footeractions = FOOTER_SAVES;
    fontnumber = 1;
    VWB_DrawPic (112, 184, C_MOUSELBACKPIC);
    DrawWindow (LSM_X - 10, LSM_Y - 5, LSM_W, LSM_H, BKGDCOLOR);
    DrawStripes (10);

    if (!loadsave)
        DrawTitle (60, C_LOADGAMEPIC, STR_LG);
    else
        DrawTitle (60, C_SAVEGAMEPIC, STR_SG);

    lastgameon = LSItems.curpos;
    for (i = 0; i < 10; i++)
        PrintLSEntry (i, TEXTCOLOR);

    DrawMenu (&LSItems, &LSMenu[0]);
}

void
DrawLoadSaveScreen (int loadsave)
{
    DrawLSList (loadsave);
    VW_UpdateScreen ();
    MenuFadeIn ();
    WaitKeyUp ();
}


////////////////////////////////////////////////////////////////////
//
// RENAME AND DELETE
//
////////////////////////////////////////////////////////////////////
static void
SaveGamePath (char *path, size_t size, int slot)
{
    snprintf (path, size, "%s/savegam%d.%s", configdir[0] ? configdir : ".", slot, saveextension);
}

static void
SetFooter (int actions)
{
    footeractions = actions;
    VWB_DrawFooter ();
}

static void
DeleteSaveGame (int slot)
{
    char path[300], question[80];

    snprintf (question, sizeof(question), "Delete saved game\n\"%s\"?", SaveGameNames[slot]);
    if (!Confirm (question))
        return;

    SaveGamePath (path, sizeof(path), slot);
    if (unlink (path) == 0)
    {
        SaveGamesAvail[slot] = 0;
        SaveGameNames[slot][0] = '\0';
        SaveGameQuick[slot] = 0;
    }
    else
        SD_PlaySound (NOWAYSND);
}

// A quick save with a name of its own is kept like any other saved game.
static void
RenameSaveGame (int slot)
{
    char path[300], input[32] = "";
    boolean ok;

    strcpy (input, SaveGameNames[slot]);
    PrintLSEntry (slot, HIGHLIGHT);
    SetFooter (FOOTER_NAME);
    VW_UpdateScreen ();
    while (Keyboard[sc_R])              // it would be typed otherwise
        IN_WaitAndProcessEvents ();
    fontnumber = 0;
    ok = US_LineInput (LSM_X + LSItems.indent + 2, LSM_Y + slot * 13 + 1, input, input, true, 31,
                       LSM_W - LSItems.indent - 30);
    fontnumber = 1;

    if (!ok || !input[strspn (input, " ")] || !strcmp (input, SaveGameNames[slot]))
    {
        SD_PlaySound (ESCPRESSEDSND);
        return;
    }

    SaveGamePath (path, sizeof(path), slot);
    if (FILE *const file = fopen (path, "r+b"))
    {
        ok = fwrite (input, sizeof(input), 1, file) == 1;
        if (fclose (file) != 0)
            ok = false;
    }
    else
        ok = false;

    if (ok)
    {
        strcpy (SaveGameNames[slot], input);
        SaveGameQuick[slot] = 0;
        ShootSnd ();
    }
    else
        SD_PlaySound (NOWAYSND);
}

// Returns the chosen line or -1. Deletes and renames on the way.
static int
ChooseSaveGame (int loadsave)
{
    int which;

    while ((which = HandleMenu (&LSItems, &LSMenu[0], TrackWhichGame)) < -1)
    {
        if (which == MENU_DELETE)
            DeleteSaveGame (LSItems.curpos);
        else
            RenameSaveGame (LSItems.curpos);

        DrawLSList (loadsave);
        PrintLSEntry (LSItems.curpos, HIGHLIGHT);
        VW_UpdateScreen ();
        IN_ClearKeysDown ();
        WaitKeyUp ();
    }
    return which;
}


///////////////////////////////////////////
//
// PRINT LOAD/SAVE GAME ENTRY W/BOX OUTLINE
//
void
PrintLSEntry (int w, int color)
{
    SETFONTCOLOR (color, BKGDCOLOR);
    DrawOutline (LSM_X + LSItems.indent, LSM_Y + w * 13, LSM_W - LSItems.indent - 15, 11, color,
                 color);
    PrintX = LSM_X + LSItems.indent + 2;
    PrintY = LSM_Y + w * 13 + 1;
    fontnumber = 0;

    if (SaveGamesAvail[w])
        US_Print (SaveGameNames[w]);
    else
        US_Print ("      - " STR_EMPTY " -");

    fontnumber = 1;
}

// Check whether the given savegame name starts with a level identifier:
// "E<digit>M<digit>" for Wolfenstein 3D, "MAP<digit><digit>" for Spear of Destiny.
// Case-insensitive.
static bool StartsWithMapIdentifier(const char *name)
{
    size_t len;

    if (name == NULL || name[0] == '\0')
        return false;

    len = strlen(name);

    // Wolfenstein 3D: E<digit>M<digit>
    if (len >= 4 &&
        (name[0] == 'E' || name[0] == 'e') &&
        name[1] >= '0' && name[1] <= '9' &&
        (name[2] == 'M' || name[2] == 'm') &&
        name[3] >= '0' && name[3] <= '9')
    {
        return true;
    }

    // Spear of Destiny with its missions: M<digit>-<digit><digit>
    if (len >= 5 && (name[0] == 'M' || name[0] == 'm') && name[1] >= '1' && name[1] <= '3' && name[2] == '-'
        && name[3] >= '0' && name[3] <= '9' && name[4] >= '0' && name[4] <= '9')
    {
        return true;
    }

    // Spear of Destiny: MAP<digit><digit>
    if (len >= 5 &&
        (name[0] == 'M' || name[0] == 'm') &&
        (name[1] == 'A' || name[1] == 'a') &&
        (name[2] == 'P' || name[2] == 'p') &&
        name[3] >= '0' && name[3] <= '9' &&
        name[4] >= '0' && name[4] <= '9')
    {
        return true;
    }

    return false;
}

// Fill the given savegame name buffer with the current level identifier.
static void FillSaveGameNameWithLevel(char *name)
{
    if (gamelayout->spear)
    {
        if (Mission_Count () > 1)
            snprintf(name, sizeof(SaveGameNames[0]), "M%d-%02d", mission, gamestate.mapon + 1);
        else
            snprintf(name, sizeof(SaveGameNames[0]), "MAP%02d", gamestate.mapon + 1);
    }
    else
        snprintf(name, sizeof(SaveGameNames[0]), "E%dM%d", gamestate.episode + 1, gamestate.mapon + 1);
}

////////////////////////////////////////////////////////////////////
//
// QUICK SAVE AND LOAD WITH THE BUMPERS
//
// They are ordinary saved games, but only three slots are used for them. The next one replaces the
// oldest, all other saved games are left alone. The name field in the file is 32 bytes long, a quick
// save has a number and a mark in the last five.
//
////////////////////////////////////////////////////////////////////
#define MAXQUICKSAVES 3
#define QUICKTITLE "Quick "
#define QUICKMARK 'Q'

static unsigned
QuickNumber (const char *header)
{
    const byte *const number = (const byte *) header + 27;

    if (header[31] != QUICKMARK || header[26] != '\0' || strncmp (header, QUICKTITLE, strlen (QUICKTITLE)))
        return 0;
    return number[0] | number[1] << 8 | number[2] << 16 | (unsigned) number[3] << 24;
}

// Returns the slot of the newest or the oldest quick save, -1 = none
static int
FindQuickSave (boolean newest, int *count)
{
    int slot = -1;

    *count = 0;
    for (int i = 0; i < 10; i++)
    {
        if (!SaveGamesAvail[i] || !SaveGameQuick[i])
            continue;
        ++*count;
        if (slot < 0 || (SaveGameQuick[i] > SaveGameQuick[slot]) == !!newest)
            slot = i;
    }
    return slot;
}

static boolean
QuickSaveExists (void)
{
    int count;

    return FindQuickSave (true, &count) >= 0;
}

static boolean
QuickSave (void)
{
    char path[300], temp[300], title[32] = "", level[32] = "";
    int count, slot;
    unsigned number = 1;
    FILE *file;
    boolean ok;

    if ((slot = FindQuickSave (true, &count)) >= 0)
        number = SaveGameQuick[slot] + 1;

    // A new slot from the bottom of the list, the player starts at the top.
    slot = -1;
    if (count < MAXQUICKSAVES)
        for (slot = 9; slot >= 0 && SaveGamesAvail[slot]; slot--)
            ;
    if (slot < 0 && count == 0)
    {
        SD_PlaySound (NOWAYSND);
        Message ("All ten slots are in use.\nDelete a saved game first.");
        SDL_Delay (2500);
        IN_ClearKeysDown ();
        return false;
    }

    snprintf (temp, sizeof(temp), "%s/savegam.tmp", configdir[0] ? configdir : ".");

    // The time tells the quick saves of a level apart.
    const time_t now = time (NULL);
    const struct tm *const clock = localtime (&now);
    FillSaveGameNameWithLevel (level);
    snprintf (title, 27, QUICKTITLE "%s %02d:%02d", level, clock ? clock->tm_hour : 0, clock ? clock->tm_min : 0);
    for (int i = 0; i < 4; i++)
        title[27 + i] = (char) (number >> 8 * i);
    title[31] = QUICKMARK;

    // The old one is only replaced when the new one is complete.
    file = fopen (temp, "wb");
    if (file == NULL)
        ok = false;
    else
    {
        hidequickhints = true;
        DrawMainMenu ();
        hidequickhints = false;
        DrawLSAction (1);
        fwrite (title, 1, 32, file);
        SaveTheGame (file, LSA_X + 8, LSA_Y + 5);
        EndLSAction ();
        ok = !ferror (file);
        if (fclose (file) != 0)
            ok = false;
    }
    if (ok)
    {
        // The slots in use from top to bottom, with the new one
        int slots[MAXQUICKSAVES + 1], used = 0;

        for (int i = 0; i < 10; i++)
            if (i == slot || (SaveGamesAvail[i] && SaveGameQuick[i]))
                if (used < (int) lengthof(slots))
                    slots[used++] = i;

        // The others move down until the free slot is on top. Without a free slot the last one goes.
        int hole = used - 1;
        if (slot >= 0)
            while (slots[hole] != slot)
                hole--;
        else
        {
            SaveGamePath (path, sizeof(path), slots[hole]);
            unlink (path);
        }
        for (; ok && hole > 0; hole--)
        {
            const int from = slots[hole - 1], to = slots[hole];
            char oldpath[300];

            SaveGamePath (oldpath, sizeof(oldpath), from);
            SaveGamePath (path, sizeof(path), to);
            ok = rename (oldpath, path) == 0;
            if (ok)
            {
                SaveGamesAvail[to] = 1;
                memmove (SaveGameNames[to], SaveGameNames[from], sizeof(SaveGameNames[0]));
                SaveGameQuick[to] = SaveGameQuick[from];
            }
            else
                SaveGamesAvail[to] = 0;
        }
        slot = slots[hole];
        SaveGamePath (path, sizeof(path), slot);
        ok = ok && rename (temp, path) == 0;
    }
    if (ok)
    {
        SaveGamesAvail[slot] = 1;
        strcpy (SaveGameNames[slot], title);
        SaveGameQuick[slot] = number;
    }

    if (ok)
        ShootSnd ();
    else
    {
        Message ("Could not save");
        SD_PlaySound (NOWAYSND);
        SDL_Delay (1500);
    }
    IN_ClearKeysDown ();
    return ok;
}

// Loads the newest one, the others are in the list.
static boolean
QuickLoad (void)
{
    char path[300];
    int count;
    FILE *file;

    if (ingame && !Confirm ("Load your last quick save?"))
        return false;

    SaveGamePath (path, sizeof(path), FindQuickSave (true, &count));
    file = fopen (path, "rb");
    if (file == NULL)
        return false;

    fseek (file, 32, SEEK_SET);
    loadedgame = true;
    hidequickhints = true;
    DrawMainMenu ();                        // over the question
    hidequickhints = false;
    DrawLSAction (0);
    LoadTheGame (file, LSA_X + 8, LSA_Y + 5);
    EndLSAction ();
    fclose (file);
    ShootSnd ();
    return true;
}

// The bumpers are shown in the rows of Load Game and Save Game, in the color of the row.
static void
DrawQuickHint (int row, byte button, boolean selected)
{
    const int y = MainItems.y + row * 13;
    SDL_Color color;

    SetTextColor (&MainMenu[row], selected);
    for (int j = 0; j < PadGlyphSize (true); j++)
        for (int i = 0; i < PadGlyphWidth (button, true); i++)
            if (PadGlyphPixel (button, true, i, j, &color))
                VWB_Bar (194 + i, y + j, 1, 1, color.r ? fontcolor : BKGDCOLOR);

    fontnumber = 0;
    PrintX = 211;
    PrintY = y + 2;
    US_Print ("Quick");
    fontnumber = 1;
}

static void
DrawQuickHints (int which)
{
    const int color = fontcolor, back = backcolor;

    if (!IN_PadActive () || hidequickhints)
        return;

    CA_CacheGrChunk (STARTFONT);
    if (QuickSaveExists ())
        DrawQuickHint (loadgame, 0xe4, which == loadgame);
    if (MainMenu[savegame].active)
        DrawQuickHint (savegame, 0xe5, which == savegame);
    SETFONTCOLOR (color, back);
}

////////////////////////////////////////////////////////////////////
//
// SAVE CURRENT GAME
//
////////////////////////////////////////////////////////////////////
int
CP_SaveGame (int quick)
{
    int which, exit = 0;
    FILE *file;
    char name[13];
    char savepath[300];
    char input[32] = "";

    strcpy (name, SaveName);

    //
    // QUICKSAVE?
    //
    if (quick)
    {
        which = LSItems.curpos;

        if (SaveGamesAvail[which])
        {
            name[7] = which + '0';

            if(configdir[0])
                snprintf(savepath, sizeof(savepath), "%s/%s", configdir, name);
            else
                strcpy(savepath, name);

            unlink (savepath);
            file = fopen (savepath, "wb");

            strcpy (input, &SaveGameNames[which][0]);

            // Update the name to the current level if the user left it
            // empty or it already contains a level identifier pattern.
            if (input[0] == '\0' || SaveGameQuick[which] || StartsWithMapIdentifier(input))
            {
                FillSaveGameNameWithLevel(input);
                strcpy (&SaveGameNames[which][0], input);
            }

            SaveGameQuick[which] = 0;
            fwrite (input, 1, 32, file);
            fseek (file, 32, SEEK_SET);
            SaveTheGame (file, LSA_X + 8, LSA_Y + 5);
            fclose (file);

            return 1;
        }
    }


    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_OPTIONS);
        CacheLump (LUMP_LOADSAVE);
    }

    DrawLoadSaveScreen (1);

    do
    {
        which = ChooseSaveGame (1);
        if (which >= 0)
        {
            char *savegamename = &SaveGameNames[which][0];
            //
            // OVERWRITE EXISTING SAVEGAME?
            //
            if (SaveGamesAvail[which])
            {
                if (!Confirm (GAMESVD))
                {
                    DrawLoadSaveScreen (1);
                    continue;
                }
                else
                {
                    // Update the name to the current level if the user left it
                    // empty or it already contains a level identifier pattern.
                    strcpy (input, savegamename);
                    if (*input == '\0' || SaveGameQuick[which] || StartsWithMapIdentifier(input))
                    {
                        FillSaveGameNameWithLevel(input);
                    }
                    DrawLoadSaveScreen (1);
                    // Shows the new name, the old one stays if the player cancels.
                    char oldname[32];
                    strcpy (oldname, savegamename);
                    strcpy (savegamename, input);
                    PrintLSEntry (which, HIGHLIGHT);
                    strcpy (savegamename, oldname);
                    VW_UpdateScreen ();
                }
            }
            else
            {
                FillSaveGameNameWithLevel(input);
            }

            ShootSnd ();

            SetFooter (FOOTER_NAME);
            name[7] = which + '0';

            fontnumber = 0;
            if (!SaveGamesAvail[which])
                VWB_Bar (LSM_X + LSItems.indent + 1, LSM_Y + which * 13 + 1,
                         LSM_W - LSItems.indent - 16, 10, BKGDCOLOR);
            VW_UpdateScreen ();

            if (US_LineInput
                (LSM_X + LSItems.indent + 2, LSM_Y + which * 13 + 1, input, input, true, 31,
                 LSM_W - LSItems.indent - 30))
            {
                SaveGamesAvail[which] = 1;
                SaveGameQuick[which] = 0;
                strcpy (&SaveGameNames[which][0], input);

                if(configdir[0])
                    snprintf(savepath, sizeof(savepath), "%s/%s", configdir, name);
                else
                    strcpy(savepath, name);

                unlink (savepath);
                file = fopen (savepath, "wb");
                fwrite (input, 32, 1, file);
                fseek (file, 32, SEEK_SET);

                DrawLSAction (1);
                SaveTheGame (file, LSA_X + 8, LSA_Y + 5);
                EndLSAction ();

                fclose (file);

                ShootSnd ();
                exit = 1;
            }
            else
            {
                VWB_Bar (LSM_X + LSItems.indent + 1, LSM_Y + which * 13 + 1,
                         LSM_W - LSItems.indent - 16, 10, BKGDCOLOR);
                PrintLSEntry (which, HIGHLIGHT);
                SetFooter (FOOTER_SAVES);
                VW_UpdateScreen ();
                SD_PlaySound (ESCPRESSEDSND);
                continue;
            }

            fontnumber = 1;
            break;
        }

    }
    while (which >= 0);

    MenuFadeOut ();

    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_LOADSAVE);
        CacheLump (LUMP_OPTIONS);
    }

    return exit;
}

////////////////////////////////////////////////////////////////////
//
// DEFINE CONTROLS
//
////////////////////////////////////////////////////////////////////
int
CP_Control (int)
{
    int which;

    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_OPTIONS);
        CacheLump (LUMP_CONTROL);
    }

    DrawCtlScreen ();
    MenuFadeIn ();
    WaitKeyUp ();

    do
    {
        which = HandleMenu (&CtlItems, CtlMenu, NULL);
        switch (which)
        {
            case CTL_MOUSEENABLE:
                mouseenabled ^= 1;
                DrawCtlScreen ();
                Cus2Items.curpos = CusItems.curpos = -1;
                ShootSnd ();
                break;

            case CTL_JOYENABLE:
                joystickenabled ^= 1;
                DrawCtlScreen ();
                Cus2Items.curpos = CusItems.curpos = -1;
                ShootSnd ();
                break;

            case CTL_MOUSESENS:
            case CTL_CUSTOMIZE:
            // [FG] extended "Customize" menus
            case CTL_CUSTOMIZE2:
            case CTL_PADOPTIONS:
                DrawCtlScreen ();
                MenuFadeIn ();
                WaitKeyUp ();
                break;

            // [FG] toggle always run
            case CTL_ALWAYSRUN:
                always_run ^= 1;
                DrawCtlScreen ();
                Cus2Items.curpos = CusItems.curpos = -1;
                ShootSnd ();
                break;

            // [FG] toggle crosshair
            case CTL_CROSSHAIR:
                crosshair ^= 1;
                DrawCtlScreen ();
                Cus2Items.curpos = CusItems.curpos = -1;
                ShootSnd ();
                break;
        }
    }
    while (which >= 0);

    MenuFadeOut ();

    if (gamelayout->spear)
    {
        UnCacheLump (LUMP_CONTROL);
        CacheLump (LUMP_OPTIONS);
    }
    return 0;
}


// [FG] vertical mouse sensitivity menu offset
static const int offset = 3 * 13;

////////////////////////////////
//
// DRAW MOUSE SENSITIVITY SCREEN
//
void
DrawMouseSens (void)
{
    ClearMScreen ();
    VWB_DrawPic (112, 184, C_MOUSELBACKPIC);
    DrawWindow (10, 80, 300, 30 + offset, BKGDCOLOR);

    WindowX = 0;
    WindowW = 320;
    PrintY = 82;
    SETFONTCOLOR (READCOLOR, BKGDCOLOR);
    US_CPrint ("Horizontal Sensitivity");
    PrintY = 82 + offset;
    SETFONTCOLOR (READCOLOR, BKGDCOLOR);
    US_CPrint ("Vertical Sensitivity");

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    PrintX = 14;
    PrintY = 95;
    US_Print (STR_SLOW);
    PrintX = 269;
    US_Print (STR_FAST);
    PrintX = 14;
    PrintY = 95 + offset;
    US_Print (STR_SLOW);
    PrintX = 269;
    US_Print (STR_FAST);

    VWB_Bar (60, 97, 200, 10, TEXTCOLOR);
    DrawOutline (60, 97, 200, 10, 0, HIGHLIGHT);
    DrawOutline (60 + 20 * mouseadjustment, 97, 20, 10, 0, READCOLOR);
    VWB_Bar (61 + 20 * mouseadjustment, 98, 19, 9, READHCOLOR);

    // [FG] vertical mouse sensitivity
    VWB_Bar (60, 97 + offset, 200, 10, TEXTCOLOR);
    DrawOutline (60, 97 + offset, 200, 10, 0, HIGHLIGHT);
    DrawOutline (60 + 20 * mouseadjustment_v, 97 + offset, 20, 10, 0, READCOLOR);
    VWB_Bar (61 + 20 * mouseadjustment_v, 98 + offset, 19, 9, READHCOLOR);

    VW_UpdateScreen ();
    MenuFadeIn ();
}


///////////////////////////
//
// ADJUST MOUSE SENSITIVITY
//
int
MouseSensitivity (int)
{
    ControlInfo ci;
    int exit = 0, oldMA, oldMA_v;
    int *ma = &mouseadjustment;

    // [FG] animate gun cursor
    int shape = C_CURSOR1PIC;
    int32_t lastBlinkTime = GetTimeCount(), timer = 8;

    oldMA = mouseadjustment;
    oldMA_v = mouseadjustment_v;
    DrawMouseSens ();
    do
    {
        // [FG] draw gun background
        VWB_Bar (30, 81 + (ma == &mouseadjustment ? offset : 0), 25, 16, BKGDCOLOR);
        // [FG] animate gun cursor
        if ((int32_t)GetTimeCount() - lastBlinkTime > timer)
        {
            lastBlinkTime = GetTimeCount();
            if (shape == C_CURSOR1PIC)
            {
                shape = C_CURSOR2PIC;
                timer = 8;
            }
            else
            {
                shape = C_CURSOR1PIC;
                timer = 70;
            }
        }
        VWB_DrawPic (33, 81 + (ma == &mouseadjustment ? 0 : offset), shape);
        VW_UpdateScreen ();

        SDL_Delay(5);
        ReadAnyControl (&ci);
        switch (ci.dir)
        {
            case dir_North:
                // [FG] horizontal mouse sensitivity
                ma = &mouseadjustment;
                SD_PlaySound (MOVEGUN1SND);
                break;
            case dir_West:
                if (*ma)
                {
                    *ma -= 1;
                    VWB_Bar (60, 97, 200, 10, TEXTCOLOR);
                    DrawOutline (60, 97, 200, 10, 0, HIGHLIGHT);
                    DrawOutline (60 + 20 * mouseadjustment, 97, 20, 10, 0, READCOLOR);
                    VWB_Bar (61 + 20 * mouseadjustment, 98, 19, 9, READHCOLOR);

                    // [FG] vertical mouse sensitivity
                    VWB_Bar (60, 97 + offset, 200, 10, TEXTCOLOR);
                    DrawOutline (60, 97 + offset, 200, 10, 0, HIGHLIGHT);
                    DrawOutline (60 + 20 * mouseadjustment_v, 97 + offset, 20, 10, 0, READCOLOR);
                    VWB_Bar (61 + 20 * mouseadjustment_v, 98 + offset, 19, 9, READHCOLOR);
                    VW_UpdateScreen ();
                    SD_PlaySound (MOVEGUN1SND);
                    TicDelay(20);
                }
                break;

            case dir_South:
                // [FG] vertical mouse sensitivity
                ma = &mouseadjustment_v;
                SD_PlaySound (MOVEGUN1SND);
                break;
            case dir_East:
                if (*ma < 9)
                {
                    *ma += 1;
                    VWB_Bar (60, 97, 200, 10, TEXTCOLOR);
                    DrawOutline (60, 97, 200, 10, 0, HIGHLIGHT);
                    DrawOutline (60 + 20 * mouseadjustment, 97, 20, 10, 0, READCOLOR);
                    VWB_Bar (61 + 20 * mouseadjustment, 98, 19, 9, READHCOLOR);

                    // [FG] vertical mouse sensitivity
                    VWB_Bar (60, 97 + offset, 200, 10, TEXTCOLOR);
                    DrawOutline (60, 97 + offset, 200, 10, 0, HIGHLIGHT);
                    DrawOutline (60 + 20 * mouseadjustment_v, 97 + offset, 20, 10, 0, READCOLOR);
                    VWB_Bar (61 + 20 * mouseadjustment_v, 98 + offset, 19, 9, READHCOLOR);
                    VW_UpdateScreen ();
                    SD_PlaySound (MOVEGUN1SND);
                    TicDelay(20);
                }
                break;

            default:
                break;
        }

        if (ci.button0 || Keyboard[sc_Space] || Keyboard[sc_Enter])
            exit = 1;
        else if (ci.button1 || Keyboard[sc_Escape])
            exit = 2;

    }
    while (!exit);

    if (exit == 2)
    {
        mouseadjustment = oldMA;
        mouseadjustment_v = oldMA_v;
        SD_PlaySound (ESCPRESSEDSND);
    }
    else
        SD_PlaySound (SHOOTSND);

    WaitKeyUp ();
    MenuFadeOut ();

    return 0;
}


///////////////////////////
//
// DRAW CONTROL MENU SCREEN
//
void
DrawCtlScreen (void)
{
    int i, x, y;

    ClearMScreen ();
    DrawStripes (10);
    DrawTitle (80, C_CONTROLPIC, "Control Menu");
    VWB_DrawPic (112, 184, C_MOUSELBACKPIC);
    DrawWindow (CTL_X - 8, CTL_Y - 5, CTL_W, CTL_H, BKGDCOLOR);
    WindowX = 0;
    WindowW = 320;
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);

    if (IN_JoyPresent())
        CtlMenu[CTL_JOYENABLE].active = 1;

    if (MousePresent)
    {
        CtlMenu[CTL_MOUSESENS].active = CtlMenu[CTL_MOUSEENABLE].active = 1;
    }

    CtlMenu[CTL_MOUSESENS].active = mouseenabled;


    DrawMenu (&CtlItems, CtlMenu);


    x = CTL_X + CtlItems.indent - 24;
    y = CTL_Y + 3;
    if (mouseenabled)
        VWB_DrawPic (x, y, C_SELECTEDPIC);
    else
        VWB_DrawPic (x, y, C_NOTSELECTEDPIC);

    y = CTL_Y + 29;
    if (joystickenabled)
        VWB_DrawPic (x, y, C_SELECTEDPIC);
    else
        VWB_DrawPic (x, y, C_NOTSELECTEDPIC);

    // [FG] toggle always run
    y = CTL_Y + 3 + CTL_ALWAYSRUN*13;
    if (always_run)
        VWB_DrawPic (x, y, C_SELECTEDPIC);
    else
        VWB_DrawPic (x, y, C_NOTSELECTEDPIC);

    // [FG] toggle crosshair
    y = CTL_Y + 3 + CTL_CROSSHAIR*13;
    if (crosshair)
        VWB_DrawPic (x, y, C_SELECTEDPIC);
    else
        VWB_DrawPic (x, y, C_NOTSELECTEDPIC);

    //
    // PICK FIRST AVAILABLE SPOT
    //
    if (CtlItems.curpos < 0 || !CtlMenu[CtlItems.curpos].active)
    {
        for (i = 0; i < CtlItems.amount; i++)
        {
            if (CtlMenu[i].active)
            {
                CtlItems.curpos = i;
                break;
            }
        }
    }

    DrawMenuGun (&CtlItems);
    VW_UpdateScreen ();
}


////////////////////////////////////////////////////////////////////
//
// CUSTOMIZE CONTROLS
//
////////////////////////////////////////////////////////////////////
enum
{ FIRE, STRAFE, RUN, OPEN };
// [FG] support up to 32 joystick buttons
static const char mbarray[4][4] = { "b0", "b1", "b2", "b3" };

static void PrintPadButton (int button)
{
    const char glyph[2] = { (char) (GLYPH_FIRST + button), 0 };

    if (button < JOYBUTTONS)
        US_Print (glyph);
}

// [FG] support up to 32 joystick buttons
int8_t order[32] = { RUN, OPEN, FIRE, STRAFE, 4, 5, 6, 7, 8, 9,
                    10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
                    20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
                    31, 31 };


// [FG] extended "Customize" menus
int
Custom2Controls (int)
{
    int which;

    DrawCustom2Screen ();
    do
    {
        which = HandleMenu (&Cus2Items, &Cus2Menu[0], FixupCustom2);
        switch (which)
        {
            case 0:
                DefineMouseBtns ();
                DrawCustMouse (1);
                break;
            case 3:
                DefineJoyBtns ();
                DrawCustJoy (0);
                break;
            // [FG] joystick buttons 2 (Wp+, Wp-, Menu, Pause)
            case 5:
                DefineJoy2Btns ();
                DrawCust2Joy (0);
                break;
            case 7:
                DefineJoy3Btns ();
                DrawCust3Joy (0);
                break;
        }
    }
    while (which >= 0);

    MenuFadeOut ();

    return 0;
}

int
CustomControls (int)
{
    int which;

    DrawCustomScreen ();
    do
    {
        which = HandleMenu (&CusItems, &CusMenu[0], FixupCustom);
        switch (which)
        {
            case 0:
                DefineKeyBtns ();
                DrawCustKeybd (0);
                break;
            case 2:
                DefineKeyMove ();
                DrawCustKeys (0);
                break;
            // [FG] keyboard buttons 2 (Wp1, Wp2, Wp3, Wp4)
            case 4:
                DefineKey2Btns ();
                DrawCust2Keybd (0);
                break;
            // [FG] keyboard buttons 3 (Wp+, Wp-, Menu, Pause)
            case 6:
                DefineKey3Btns ();
                DrawCust3Keybd (0);
                break;
            // [FG] keyboard buttons 4 (StrLft, StrRgt)
            case 8:
                DefineKey4Btns ();
                DrawCust4Keybd (0);
                break;
        }
    }
    while (which >= 0);

    MenuFadeOut ();

    return 0;
}


////////////////////////
//
// DEFINE THE MOUSE BUTTONS
//
void
DefineMouseBtns (void)
{
    CustomCtrls mouseallowed = { 0, 1, 1, 1 };
    EnterCtrlData (2, &mouseallowed, DrawCustMouse, PrintCustMouse, MOUSE);
}


////////////////////////
//
// DEFINE THE JOYSTICK BUTTONS
//
void
DefineJoyBtns (void)
{
    CustomCtrls joyallowed = { 1, 1, 1, 1 };
    EnterCtrlData (5, &joyallowed, DrawCustJoy, PrintCustJoy, JOYSTICK);
}

// [FG] joystick buttons 2 (Wp+, Wp-, Menu, Pause)
void
DefineJoy2Btns (void)
{
    CustomCtrls joyallowed = { 1, 1, 1, 1 };
    EnterCtrlData (7, &joyallowed, DrawCust2Joy, PrintCust2Joy, JOYSTICK2);
}

// [FG] joystick buttons 3 (StrLft, StrRgt)
void
DefineJoy3Btns (void)
{
    CustomCtrls joyallowed = { 1, 1, 0, 0 };
    EnterCtrlData (9, &joyallowed, DrawCust3Joy, PrintCust3Joy, JOYSTICK3);
}


////////////////////////
//
// DEFINE THE KEYBOARD BUTTONS
//
void
DefineKeyBtns (void)
{
    CustomCtrls keyallowed = { 1, 1, 1, 1 };
    EnterCtrlData (2, &keyallowed, DrawCustKeybd, PrintCustKeybd, KEYBOARDBTNS);
}

// [FG] keyboard buttons 2 (Wp1, Wp2, Wp3, Wp4)
void
DefineKey2Btns (void)
{
    CustomCtrls keyallowed = { 1, 1, 1, 1 };
    EnterCtrlData (6, &keyallowed, DrawCust2Keybd, PrintCust2Keybd, KEYBOARD2BTNS);
}

// [FG] keyboard buttons 3 (Wp+, Wp-, Menu, Pause)
void
DefineKey3Btns (void)
{
    CustomCtrls keyallowed = { 1, 1, 1, 1 };
    EnterCtrlData (8, &keyallowed, DrawCust3Keybd, PrintCust3Keybd, KEYBOARD3BTNS);
}

// [FG] keyboard buttons 4 (StrLft, StrRgt)
void
DefineKey4Btns (void)
{
    CustomCtrls keyallowed = { 1, 1, 0, 0 };
    EnterCtrlData (10, &keyallowed, DrawCust4Keybd, PrintCust4Keybd, KEYBOARD4BTNS);
}


////////////////////////
//
// DEFINE THE KEYBOARD BUTTONS
//
void
DefineKeyMove (void)
{
    CustomCtrls keyallowed = { 1, 1, 1, 1 };
    EnterCtrlData (4, &keyallowed, DrawCustKeys, PrintCustKeys, KEYBOARDMOVE);
}


////////////////////////
//
// ENTER CONTROL DATA FOR ANY TYPE OF CONTROL
//
enum
{ FWRD, RIGHT, BKWD, LEFT };
int moveorder[4] = { LEFT, RIGHT, FWRD, BKWD };

void
EnterCtrlData (int index, CustomCtrls * cust, void (*DrawRtn) (int), void (*PrintRtn) (int),
               int type)
{
    int j, exit, tick, redraw, which = 0, x, picked, lastFlashTime;
    ControlInfo ci;


    ShootSnd ();
    PrintY = CST_Y + 13 * index;
    IN_ClearKeysDown ();
    exit = 0;
    redraw = 1;
    //
    // FIND FIRST SPOT IN ALLOWED ARRAY
    //
    for (j = 0; j < 4; j++)
        if (cust->allowed[j])
        {
            which = j;
            break;
        }

    do
    {
        if (redraw)
        {
            x = CST_START + CST_SPC * which;
            DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);

            DrawRtn (1);
            DrawWindow (x - 2, PrintY, CST_SPC, 11, TEXTCOLOR);
            DrawOutline (x - 2, PrintY, CST_SPC, 11, 0, HIGHLIGHT);
            SETFONTCOLOR (0, TEXTCOLOR);
            PrintRtn (which);
            PrintX = x;
            SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
            VW_UpdateScreen ();
            WaitKeyUp ();
            redraw = 0;
        }

        SDL_Delay(5);
        ReadAnyControl (&ci);

        // [FG] extended "Customize" menus
        if (type == MOUSE || type == JOYSTICK || type == JOYSTICK2 || type == JOYSTICK3)
            if (IN_KeyDown (sc_Enter) || IN_KeyDown (sc_Control) || IN_KeyDown (sc_Alt))
            {
                IN_ClearKeysDown ();
                ci.button0 = ci.button1 = false;
            }

        //
        // CHANGE BUTTON VALUE?
        //
        // [FG] extended "Customize" menus, support up to 32 joystick buttons
        const bool ispad = type == JOYSTICK || type == JOYSTICK2 || type == JOYSTICK3;
        if ((type == MOUSE && (ci.button0 | ci.button1 | ci.button2 | ci.button3)) ||
            (ispad && (IN_JoyButtons() & 1)) ||
            ((type == KEYBOARD4BTNS || type == KEYBOARD3BTNS || type == KEYBOARD2BTNS ||
              type == KEYBOARDBTNS || type == KEYBOARDMOVE) && LastScan == sc_Enter))
        {
            lastFlashTime = GetTimeCount();
            tick = picked = 0;
            SETFONTCOLOR (0, TEXTCOLOR);

            // [FG] extended "Customize" menus
            if (type == KEYBOARD4BTNS || type == KEYBOARD3BTNS || type == KEYBOARD2BTNS ||
                type == KEYBOARDBTNS || type == KEYBOARDMOVE)
                IN_ClearKeysDown ();

            // A starts the assignment, it must be released before it can be assigned itself.
            if (ispad)
            {
                while (IN_JoyButtons())
                    IN_WaitAndProcessEvents();
                ci.button1 = false;
            }

            while(1)
            {
                int button, result = 0;

                //
                // FLASH CURSOR
                //
                if (GetTimeCount() - lastFlashTime > 10)
                {
                    switch (tick)
                    {
                        case 0:
                            VWB_Bar (x, PrintY + 1, CST_SPC - 2, 10, TEXTCOLOR);
                            break;
                        case 1:
                            PrintX = x;
                            US_Print ("?");
                            SD_PlaySound (HITWALLSND);
                    }
                    tick ^= 1;
                    lastFlashTime = GetTimeCount();
                    VW_UpdateScreen ();
                }
                else SDL_Delay(5);

                //
                // WHICH TYPE OF INPUT DO WE PROCESS?
                //
                switch (type)
                {
                    case MOUSE:
                        button = IN_MouseButtons();
                        switch (button)
                        {
                            case 1:
                                result = 1;
                                break;
                            case 2:
                                result = 2;
                                break;
                            case 4:
                                result = 3;
                                break;
                        }

                        if (result)
                        {
                            for (int z = 0; z < 4; z++)
                                if (order[which] == buttonmouse[z])
                                {
                                    buttonmouse[z] = bt_nobutton;
                                    break;
                                }

                            buttonmouse[result - 1] = order[which];
                            picked = 1;
                            SD_PlaySound (SHOOTDOORSND);
                        }
                        break;

                    case JOYSTICK:
                        button = IN_JoyButtons();
                        // [FG] support up to 32 joystick buttons
                        for (int i = 0; i < 32; i++)
                        {
                          if (button & (1 << i))
                          {
                            result = i + 1;
                            break;
                          }
                        }

                        if (result)
                        {
                            // [FG] support up to 32 joystick buttons
                            for (int z = 0; z < 32; z++)
                            {
                                if (order[which] == buttonjoy[z])
                                {
                                    buttonjoy[z] = bt_nobutton;
                                }
                            }

                            buttonjoy[result - 1] = order[which];
                            picked = 1;
                            SD_PlaySound (SHOOTDOORSND);

                        }
                        break;

                    // [FG] joystick buttons 2 (Wp+, Wp-, Menu, Pause)
                    case JOYSTICK2:
                        button = IN_JoyButtons();
                        // [FG] support up to 32 joystick buttons
                        for (int i = 0; i < 32; i++)
                        {
                          if (button & (1 << i))
                          {
                            result = i + 1;
                            break;
                          }
                        }

                        if (result)
                        {
                            // [FG] support up to 32 joystick buttons
                            for (int z = 0; z < 32; z++)
                            {
                                if (which+8 == buttonjoy[z])
                                {
                                    buttonjoy[z] = bt_nobutton;
                                }
                            }

                            buttonjoy[result - 1] = which+8;
                            picked = 1;
                            SD_PlaySound (SHOOTDOORSND);
                        }
                        break;

                    // [FG] joystick buttons 3 (StrLft, StrRgt)
                    case JOYSTICK3:
                        button = IN_JoyButtons();
                        // [FG] support up to 32 joystick buttons
                        for (int i = 0; i < 32; i++)
                        {
                          if (button & (1 << i))
                          {
                            result = i + 1;
                            break;
                          }
                        }

                        if (result)
                        {
                            // [FG] support up to 32 joystick buttons
                            for (int z = 0; z < 32; z++)
                            {
                                if (which+12 == buttonjoy[z])
                                {
                                    buttonjoy[z] = bt_nobutton;
                                }
                            }

                            buttonjoy[result - 1] = which+12;
                            picked = 1;
                            SD_PlaySound (SHOOTDOORSND);
                        }
                        break;

                    case KEYBOARDBTNS:
                        if (LastScan && LastScan != sc_Escape)
                        {
                            buttonscan[order[which]] = LastScan;
                            picked = 1;
                            ShootSnd ();
                            IN_ClearKeysDown ();
                        }
                        break;

                    // [FG] keyboard buttons 2 (Wp1, Wp2, Wp3, Wp4)
                    case KEYBOARD2BTNS:
                        if (LastScan && LastScan != sc_Escape)
                        {
                            buttonscan[which+4] = LastScan;
                            picked = 1;
                            ShootSnd ();
                            IN_ClearKeysDown ();
                        }
                        break;

                    // [FG] keyboard buttons 3 (Wp+, Wp-, Menu, Pause)
                    case KEYBOARD3BTNS:
                        if (LastScan && LastScan != sc_Escape)
                        {
                            buttonscan[which+8] = LastScan;
                            picked = 1;
                            ShootSnd ();
                            IN_ClearKeysDown ();
                        }
                        break;

                    // [FG] keyboard buttons 4 (StrLft, StrRgt)
                    case KEYBOARD4BTNS:
                        if (LastScan && LastScan != sc_Escape)
                        {
                            buttonscan[which+12] = LastScan;
                            picked = 1;
                            ShootSnd ();
                            IN_ClearKeysDown ();
                        }
                        break;

                    case KEYBOARDMOVE:
                        if (LastScan && LastScan != sc_Escape)
                        {
                            dirscan[moveorder[which]] = LastScan;
                            picked = 1;
                            ShootSnd ();
                            IN_ClearKeysDown ();
                        }
                        break;
                }

                //
                // EXIT INPUT?
                //
                if (IN_KeyDown (sc_Escape) || (!ispad && ci.button1))
                {
                    picked = 1;
                    SD_PlaySound (ESCPRESSEDSND);
                }

                if(picked) break;

                ReadAnyControl (&ci);
            }

            SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
            redraw = 1;
            WaitKeyUp ();
            continue;
        }

        if (ci.button1 || IN_KeyDown (sc_Escape))
            exit = 1;

        //
        // MOVE TO ANOTHER SPOT?
        //
        switch (ci.dir)
        {
            case dir_West:
                do
                {
                    which--;
                    if (which < 0)
                        which = 3;
                }
                while (!cust->allowed[which]);
                redraw = 1;
                SD_PlaySound (MOVEGUN1SND);
                while (ReadAnyControl (&ci), ci.dir != dir_None) SDL_Delay(5);
                IN_ClearKeysDown ();
                break;

            case dir_East:
                do
                {
                    which++;
                    if (which > 3)
                        which = 0;
                }
                while (!cust->allowed[which]);
                redraw = 1;
                SD_PlaySound (MOVEGUN1SND);
                while (ReadAnyControl (&ci), ci.dir != dir_None) SDL_Delay(5);
                IN_ClearKeysDown ();
                break;
            case dir_North:
            case dir_South:
                exit = 1;
            default:
                break;
        }
    }
    while (!exit);

    SD_PlaySound (ESCPRESSEDSND);
    WaitKeyUp ();
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
}


////////////////////////
//
// FIXUP GUN CURSOR OVERDRAW SHIT
//
// [FG] extended "Customize" menus
void
FixupCustom2 (int w)
{
    static int lastwhich = -1;
    int y = CST_Y + 26 + w * 13;


    VWB_Hlin (7, 32, y - 1, DEACTIVE);
    VWB_Hlin (7, 32, y + 12, BORD2COLOR);
    if (!gamelayout->spear)
    {
        VWB_Hlin (7, 32, y - 2, BORDCOLOR);
        VWB_Hlin (7, 32, y + 13, BORDCOLOR);
    }
    else
    {
        VWB_Hlin (7, 32, y - 2, BORD2COLOR);
        VWB_Hlin (7, 32, y + 13, BORD2COLOR);
    }

    switch (w)
    {
        case 0:
            DrawCustMouse (1);
            break;
        case 3:
            DrawCustJoy (1);
            break;
        // [FG] joystick buttons 2 (Wp+, Wp-, Menu, Pause)
        case 5:
            DrawCust2Joy (1);
            break;
        // [FG] joystick buttons 3 (StrLft, StrRgt)
        case 7:
            DrawCust3Joy (1);
            break;
    }


    if (lastwhich >= 0)
    {
        y = CST_Y + 26 + lastwhich * 13;
        VWB_Hlin (7, 32, y - 1, DEACTIVE);
        VWB_Hlin (7, 32, y + 12, BORD2COLOR);
        if (!gamelayout->spear)
        {
            VWB_Hlin (7, 32, y - 2, BORDCOLOR);
            VWB_Hlin (7, 32, y + 13, BORDCOLOR);
        }
        else
        {
            VWB_Hlin (7, 32, y - 2, BORD2COLOR);
            VWB_Hlin (7, 32, y + 13, BORD2COLOR);
        }

        if (lastwhich != w)
            switch (lastwhich)
            {
                case 0:
                    DrawCustMouse (0);
                    break;
                case 3:
                    DrawCustJoy (0);
                    break;
                // [FG] joystick buttons 2 (Wp+, Wp-, Menu, Pause)
                case 5:
                    DrawCust2Joy (0);
                    break;
                // [FG] joystick buttons 3 (StrLft, StrRgt)
                case 7:
                    DrawCust3Joy (0);
                    break;
            }
    }

    lastwhich = w;
}

void
FixupCustom (int w)
{
    static int lastwhich = -1;
    int y = CST_Y + 26 + w * 13;


    VWB_Hlin (7, 32, y - 1, DEACTIVE);
    VWB_Hlin (7, 32, y + 12, BORD2COLOR);
    if (!gamelayout->spear)
    {
        VWB_Hlin (7, 32, y - 2, BORDCOLOR);
        VWB_Hlin (7, 32, y + 13, BORDCOLOR);
    }
    else
    {
        VWB_Hlin (7, 32, y - 2, BORD2COLOR);
        VWB_Hlin (7, 32, y + 13, BORD2COLOR);
    }

    switch (w)
    {
        case 0:
            DrawCustKeybd (1);
            break;
        case 2:
            DrawCustKeys (1);
            break;
        // [FG] keyboard buttons 2 (Wp1, Wp2, Wp3, Wp4)
        case 4:
            DrawCust2Keybd (1);
            break;
        // [FG] keyboard buttons 3 (Wp+, Wp-, Menu, Pause)
        case 6:
            DrawCust3Keybd (1);
            break;
        // [FG] keyboard buttons 4 (StrLft, StrRgt)
        case 8:
            DrawCust4Keybd (1);
            break;
    }


    if (lastwhich >= 0)
    {
        y = CST_Y + 26 + lastwhich * 13;
        VWB_Hlin (7, 32, y - 1, DEACTIVE);
        VWB_Hlin (7, 32, y + 12, BORD2COLOR);
        if (!gamelayout->spear)
        {
            VWB_Hlin (7, 32, y - 2, BORDCOLOR);
            VWB_Hlin (7, 32, y + 13, BORDCOLOR);
        }
        else
        {
            VWB_Hlin (7, 32, y - 2, BORD2COLOR);
            VWB_Hlin (7, 32, y + 13, BORD2COLOR);
        }

        if (lastwhich != w)
            switch (lastwhich)
            {
        case 0:
            DrawCustKeybd (0);
            break;
        case 2:
            DrawCustKeys (0);
            break;
        // [FG] keyboard buttons 2 (Wp1, Wp2, Wp3, Wp4)
        case 4:
            DrawCust2Keybd (0);
            break;
        // [FG] keyboard buttons 3 (Wp+, Wp-, Menu, Pause)
        case 6:
            DrawCust3Keybd (0);
            break;
        // [FG] keyboard buttons 4 (StrLft, StrRgt)
        case 8:
            DrawCust4Keybd (0);
            break;
            }
    }

    lastwhich = w;
}


////////////////////////
//
// DRAW CUSTOMIZE SCREEN
//
// [FG] extended "Customize" menus
void
DrawCustom2Screen (void)
{
    int i;


    ClearMScreen ();
    WindowX = 0;
    WindowW = 320;
    VWB_DrawPic (112, 184, C_MOUSELBACKPIC);
    DrawStripes (10);
    DrawTitle (80, C_CUSTOMIZEPIC, "Customize Controls");
    PrintY = CST_Y;

    //
    // MOUSE
    //
    if (!gamelayout->spear)
    {
        SETFONTCOLOR (READCOLOR, BKGDCOLOR);
        US_CPrint ("Mouse\n");
    }
    else
    {
        PrintY += 13;
        VWB_DrawPic (128, 48, C_MOUSEPIC);
    }

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    PrintX = CST_START;
    US_Print (STR_CRUN);
    PrintX = CST_START + CST_SPC * 1;
    US_Print (STR_COPEN);
    PrintX = CST_START + CST_SPC * 2;
    US_Print (STR_CFIRE);
    PrintX = CST_START + CST_SPC * 3;
    US_Print (STR_CSTRAFE "\n");
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCustMouse (0);
    US_Print ("\n");


    //
    // JOYSTICK/PAD
    //
    if (!gamelayout->spear)
    {
        SETFONTCOLOR (READCOLOR, BKGDCOLOR);
        US_CPrint ("Controller\n");
    }
    else
    {
        PrintY += 13;
        VWB_DrawPic (40, 88, C_JOYSTICKPIC);
    }

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    PrintX = CST_START;
    US_Print (STR_CRUN);
    PrintX = CST_START + CST_SPC * 1;
    US_Print (STR_COPEN);
    PrintX = CST_START + CST_SPC * 2;
    US_Print (STR_CFIRE);
    PrintX = CST_START + CST_SPC * 3;
    US_Print (STR_CSTRAFE "\n");
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCustJoy (0);
    US_Print ("\n");

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    PrintX = CST_START;
    US_Print ("Wp+");
    PrintX = CST_START + CST_SPC * 1;
    US_Print ("Wp-");
    PrintX = CST_START + CST_SPC * 2;
    US_Print ("Menu");
    PrintX = CST_START + CST_SPC * 3;
    US_Print ("Pause" "\n");
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCust2Joy (0);
    US_Print ("\n");

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    PrintX = CST_START;
    US_Print ("StrLft");
    PrintX = CST_START + CST_SPC * 1;
    US_Print ("StrRgt" "\n");
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCust3Joy (0);
    US_Print ("\n");

    //
    // PICK STARTING POINT IN MENU
    //
    if (Cus2Items.curpos < 0)
        for (i = 0; i < Cus2Items.amount; i++)
            if (Cus2Menu[i].active)
            {
                Cus2Items.curpos = i;
                break;
            }


    VW_UpdateScreen ();
    MenuFadeIn ();
}

void
DrawCustomScreen (void)
{
    int i;


    ClearMScreen ();
    WindowX = 0;
    WindowW = 320;
    VWB_DrawPic (112, 184, C_MOUSELBACKPIC);
    DrawStripes (10);
    DrawTitle (80, C_CUSTOMIZEPIC, "Customize Controls");
    PrintY = CST_Y;

    //
    // KEYBOARD
    //
    if (!gamelayout->spear)
    {
        SETFONTCOLOR (READCOLOR, BKGDCOLOR);
        US_CPrint ("Keyboard\n");
    }
    else
    {
        PrintY += 13;
        VWB_DrawPic (112, 42, C_KEYBOARDPIC);
    }

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    PrintX = CST_START;
    US_Print (STR_CRUN);
    PrintX = CST_START + CST_SPC * 1;
    US_Print (STR_COPEN);
    PrintX = CST_START + CST_SPC * 2;
    US_Print (STR_CFIRE);
    PrintX = CST_START + CST_SPC * 3;
    US_Print (STR_CSTRAFE "\n");
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCustKeybd (0);
    US_Print ("\n");


    //
    // KEYBOARD MOVE KEYS
    //
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    PrintX = CST_START;
    US_Print (STR_LEFT);
    PrintX = CST_START + CST_SPC * 1;
    US_Print (STR_RIGHT);
    PrintX = CST_START + CST_SPC * 2;
    US_Print (STR_FRWD);
    PrintX = CST_START + CST_SPC * 3;
    US_Print (STR_BKWD "\n");
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCustKeys (0);
    US_Print ("\n");

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    PrintX = CST_START;
    US_Print ("Wp1");
    PrintX = CST_START + CST_SPC * 1;
    US_Print ("Wp2");
    PrintX = CST_START + CST_SPC * 2;
    US_Print ("Wp3");
    PrintX = CST_START + CST_SPC * 3;
    US_Print ("Wp4" "\n");
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCust2Keybd (0);
    US_Print ("\n");

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    PrintX = CST_START;
    US_Print ("Wp+");
    PrintX = CST_START + CST_SPC * 1;
    US_Print ("Wp-");
    PrintX = CST_START + CST_SPC * 2;
    US_Print ("Menu");
    PrintX = CST_START + CST_SPC * 3;
    US_Print ("Pause" "\n");
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCust3Keybd (0);
    US_Print ("\n");

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    PrintX = CST_START;
    US_Print ("StrLft");
    PrintX = CST_START + CST_SPC * 1;
    US_Print ("StrRgt" "\n");
    DrawWindow (5, PrintY - 1, 310, 13, BKGDCOLOR);
    DrawCust4Keybd (0);
    US_Print ("\n");

    //
    // PICK STARTING POINT IN MENU
    //
    if (CusItems.curpos < 0)
        for (i = 0; i < CusItems.amount; i++)
            if (CusMenu[i].active)
            {
                CusItems.curpos = i;
                break;
            }


    VW_UpdateScreen ();
    MenuFadeIn ();
}


void
PrintCustMouse (int i)
{
    int j;

    for (j = 0; j < 4; j++)
        if (order[i] == buttonmouse[j])
        {
            PrintX = CST_START + CST_SPC * i;
            US_Print (mbarray[j]);
            break;
        }
}

void
DrawCustMouse (int hilight)
{
    int i, color;


    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    if (!mouseenabled)
    {
        SETFONTCOLOR (DEACTIVE, BKGDCOLOR);
        CusMenu[0].active = 0;
    }
    else
        CusMenu[0].active = 1;

    PrintY = CST_Y + 13 * 2;
    for (i = 0; i < 4; i++)
        PrintCustMouse (i);
}

void
PrintCustJoy (int i)
{
    // [FG] support up to 32 joystick buttons
    for (int j = 0; j < 32; j++)
    {
        if (order[i] == buttonjoy[j])
        {
            PrintX = CST_START + CST_SPC * i;
            PrintPadButton (j);
            break;
        }
    }
}

// [FG] joystick buttons 2 (Wp+, Wp-, Menu, Pause)
void
PrintCust2Joy (int i)
{
    // [FG] support up to 32 joystick buttons
    for (int j = 0; j < 32; j++)
    {
        if (i + 8 == buttonjoy[j])
        {
            PrintX = CST_START + CST_SPC * i;
            PrintPadButton (j);
            break;
        }
    }
}

// [FG] joystick buttons 3 (StrLft, StrRgt)
void
PrintCust3Joy (int i)
{
    // [FG] support up to 32 joystick buttons
    for (int j = 0; j < 32; j++)
    {
        if (i + 12 == buttonjoy[j])
        {
            PrintX = CST_START + CST_SPC * i;
            PrintPadButton (j);
            break;
        }
    }
}

void
DrawCustJoy (int hilight)
{
    int i, color;

    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    if (!joystickenabled)
    {
        SETFONTCOLOR (DEACTIVE, BKGDCOLOR);
        Cus2Menu[3].active = 0;
    }
    else
        Cus2Menu[3].active = 1;

    // [FG] redraw other joystick buttons lines
    if (hilight)
    {
        DrawCust2Joy(0);
        DrawCust3Joy(0);
    }

    PrintY = CST_Y + 13 * 5;
    VWB_Bar(CST_START, PrintY - 1, 310 - CST_START + 5, 13, BKGDCOLOR);
    for (i = 0; i < 4; i++)
        PrintCustJoy (i);
}

// [FG] joystick buttons 2 (Wp+, Wp-, Menu, Pause)
void
DrawCust2Joy (int hilight)
{
    int i, color;

    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    if (!joystickenabled)
    {
        SETFONTCOLOR (DEACTIVE, BKGDCOLOR);
        Cus2Menu[5].active = 0;
    }
    else
        Cus2Menu[5].active = 1;

    // [FG] redraw other joystick buttons lines
    if (hilight)
    {
        DrawCustJoy(0);
        DrawCust3Joy(0);
    }

    PrintY = CST_Y + 13 * 7;
    VWB_Bar(CST_START, PrintY - 1, 310 - CST_START + 5, 13, BKGDCOLOR);
    for (i = 0; i < 4; i++)
        PrintCust2Joy (i);
}

// [FG] joystick buttons 3 (StrLft, StrRgt)
void
DrawCust3Joy (int hilight)
{
    int i, color;

    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    if (!joystickenabled)
    {
        SETFONTCOLOR (DEACTIVE, BKGDCOLOR);
        Cus2Menu[7].active = 0;
    }
    else
        Cus2Menu[7].active = 1;

    // [FG] redraw other joystick buttons lines
    if (hilight)
    {
        DrawCustJoy(0);
        DrawCust2Joy(0);
    }

    PrintY = CST_Y + 13 * 9;
    VWB_Bar(CST_START, PrintY - 1, 310 - CST_START + 5, 13, BKGDCOLOR);
    for (i = 0; i < 4; i++)
        PrintCust3Joy (i);
}


void
PrintCustKeybd (int i)
{
    PrintX = CST_START + CST_SPC * i;
    US_Print ((const char *) IN_GetScanName (buttonscan[order[i]]));
}

// [FG] keyboard buttons 2 (Wp1, Wp2, Wp3, Wp4)
void
PrintCust2Keybd (int i)
{
    PrintX = CST_START + CST_SPC * i;
    US_Print ((const char *) IN_GetScanName (buttonscan[i+4]));
}

// [FG] keyboard buttons 3 (Wp+, Wp-, Menu, Pause)
void
PrintCust3Keybd (int i)
{
    PrintX = CST_START + CST_SPC * i;
    US_Print ((const char *) IN_GetScanName (buttonscan[i+8]));
}

// [FG] keyboard buttons 4 (StrLft, StrRgt)
void
PrintCust4Keybd (int i)
{
    PrintX = CST_START + CST_SPC * i;
    US_Print ((const char *) IN_GetScanName (buttonscan[i+12]));
}

void
DrawCustKeybd (int hilight)
{
    int i, color;


    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    PrintY = CST_Y + 13 * 2;
    for (i = 0; i < 4; i++)
        PrintCustKeybd (i);
}

// [FG] keyboard buttons 2 (Wp1, Wp2, Wp3, Wp4)
void
DrawCust2Keybd (int hilight)
{
    int i, color;


    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    PrintY = CST_Y + 13 * 6;
    for (i = 0; i < 4; i++)
        PrintCust2Keybd (i);
}

// [FG] keyboard buttons 3 (Wp+, Wp-, Menu, Pause)
void
DrawCust3Keybd (int hilight)
{
    int i, color;


    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    PrintY = CST_Y + 13 * 8;
    for (i = 0; i < 4; i++)
        PrintCust3Keybd (i);
}

// [FG] keyboard buttons 4 (StrLft, StrRgt)
void
DrawCust4Keybd (int hilight)
{
    int i, color;


    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    PrintY = CST_Y + 13 * 10;
    for (i = 0; i < 2; i++)
        PrintCust4Keybd (i);
}

void
PrintCustKeys (int i)
{
    PrintX = CST_START + CST_SPC * i;
    US_Print ((const char *) IN_GetScanName (dirscan[moveorder[i]]));
}

void
DrawCustKeys (int hilight)
{
    int i, color;


    color = TEXTCOLOR;
    if (hilight)
        color = HIGHLIGHT;
    SETFONTCOLOR (color, BKGDCOLOR);

    PrintY = CST_Y + 13 * 4;
    for (i = 0; i < 4; i++)
        PrintCustKeys (i);
}


////////////////////////////////////////////////////////////////////
//
// CHANGE SCREEN VIEWING SIZE
//
////////////////////////////////////////////////////////////////////
int
CP_ChangeView (int)
{
    int exit = 0, oldview, newview;
    ControlInfo ci;

    WindowX = WindowY = 0;
    WindowW = 320;
    WindowH = 200;
    newview = oldview = viewsize;
    DrawChangeView (oldview);
    MenuFadeIn ();

    do
    {
        CheckPause ();
        SDL_Delay(5);
        ReadAnyControl (&ci);
        switch (ci.dir)
        {
            case dir_South:
            case dir_West:
                newview--;
                if (newview < 4)
                    newview = 4;
                if(newview >= 19) DrawChangeView(newview);
                else ShowViewSize (newview);
                VW_UpdateScreen ();
                SD_PlaySound (HITWALLSND);
                TicDelay (10);
                break;

            case dir_North:
            case dir_East:
                newview++;
                if (newview >= 21)
                {
                    newview = 21;
                    DrawChangeView(newview);
                }
                else ShowViewSize (newview);
                VW_UpdateScreen ();
                SD_PlaySound (HITWALLSND);
                TicDelay (10);
                break;

            default:
                break;
        }

        if (ci.button0 || Keyboard[sc_Enter])
            exit = 1;
        else if (ci.button1 || Keyboard[sc_Escape])
        {
            SD_PlaySound (ESCPRESSEDSND);
            MenuFadeOut ();
            if(screenHeight % 200 != 0)
                VL_ClearScreen(0);
            return 0;
        }
    }
    while (!exit);

    if (oldview != newview)
    {
        SD_PlaySound (SHOOTSND);
        Message (STR_THINK "...");
        NewViewSize (newview);
    }

    ShootSnd ();
    MenuFadeOut ();
    if(screenHeight % 200 != 0)
        VL_ClearScreen(0);

    return 0;
}


/////////////////////////////
//
// DRAW THE CHANGEVIEW SCREEN
//
void
DrawChangeView (int view)
{
    int rescaledHeight = screenHeight / scaleFactor;
    if(view != 21) VWB_Bar (0, rescaledHeight - 40, 320, 40, bordercol);

    ShowViewSize (view);

    PrintY = (screenHeight / scaleFactor) - 39;
    WindowX = 0;
    WindowY = 320;                                  // TODO: Check this!
    SETFONTCOLOR (HIGHLIGHT, BKGDCOLOR);

    US_CPrint (IN_PadActive() ? "Use " PAD_DPAD " to size\n" : STR_SIZE1 "\n");
    US_CPrint (IN_PadActive() ? PAD_A " to accept\n" : STR_SIZE2 "\n");
    US_CPrint (IN_PadActive() ? PAD_B " to cancel" : STR_SIZE3);
    VW_UpdateScreen ();
}


////////////////////////////////////////////////////////////////////
//
// SETTINGS: DISPLAY, VOLUME AND GAMEPLAY
//
// The distances of the gun, the lamps and the text are the ones of the main menu and the control menu.
// The box below explains the selected line.
//
////////////////////////////////////////////////////////////////////
#define SET_TITLEY  55
#define SET_HELPY   141
#define SET_HELPH   29
#define SET_BARX    180
#define SET_LAMP    32
#define SET_INDENT  56
#define SET_BARW    100

// Title of the screens that the original does not have
static void
DrawExtraScreen (const char *title, int titley, int x, int y, int w, int h)
{
    ClearMScreen ();
    VWB_DrawPic (112, 184, C_MOUSELBACKPIC);
    DrawStripes (10);
    VWB_DrawPic (84, 0, C_OPTIONSPIC);
    DrawWindow (x, y, w, h, BKGDCOLOR);

    fontnumber = 1;
    WindowX = 0;
    WindowW = 320;
    PrintY = titley;
    SETFONTCOLOR (READHCOLOR, BKGDCOLOR);
    US_CPrint (title);
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
}

// One line of the explanation in the small font. A line that is too long is cut, it must never stop the game.
static void
DrawHelpLine (int line, const char *text, boolean lit)
{
    char buffer[80];
    word w, h;

    snprintf (buffer, sizeof(buffer), "%s", text);
    fontnumber = 0;
    for (USL_MeasureString (buffer, &w, &h); w > CTL_W - 12 && buffer[0]; USL_MeasureString (buffer, &w, &h))
        buffer[strlen (buffer) - 1] = '\0';

    SETFONTCOLOR (lit ? READCOLOR : TEXTCOLOR, BKGDCOLOR);
    PrintX = CTL_X - 8 + (CTL_W - w) / 2;
    PrintY = SET_HELPY + 4 + line * 11;
    US_Print (buffer);
    fontnumber = 1;
}

static void
DrawHelp (const char *first, const char *second, boolean firstlit, boolean secondlit)
{
    const int color = fontcolor, back = backcolor;

    VWB_Bar (CTL_X - 7, SET_HELPY + 1, CTL_W - 2, SET_HELPH - 2, BKGDCOLOR);
    DrawHelpLine (0, first, firstlit);
    DrawHelpLine (1, second, secondlit);
    SETFONTCOLOR (color, back);
}

enum { SET_SWITCH, SET_SLIDER, SET_DETAIL };

struct setting_t
{
    const char *title, *key;
    int kind;
    const char *on, *off;       // for a slider and the detail two lines that are always the same
};

struct settingscreen_t
{
    const char *title;
    const setting_t *settings;
    CP_itemtype *menu;
    CP_iteminfo items;
};

// The picture is drawn with so many times the detail of the original 320x200.
static const struct { unsigned scale; const char *name, *help; } details[] = {
    {1, "Original", "Original: big pixels, exactly like in 1992."},
    {2, "Medium", "Medium: smaller pixels than in 1992."},
    {4, "High", "High: sharp walls and distant enemies."},
    {6, "Maximum", "Maximum: the sharpest picture."}
};

static const setting_t displaysettings[] = {
    {"Detail", "scale", SET_DETAIL, "", ""},
    {"Fullscreen", "fullscreen", SET_SWITCH, "The game fills the whole screen.", "The game runs in a window."},
    {"Widescreen", "widescreen", SET_SWITCH, "You see more on the left and right.", "Original shape, with empty sides."},
    {"Smooth Motion", "smooth", SET_SWITCH, "Movement is as smooth as possible.", "Movement is less smooth, like in 1992."}
};

static const setting_t volumesettings[] = {
    {"Effects", "soundvolume", SET_SLIDER, "How loud shots, voices and doors are.", ""},
    {"Music", "musicvolume", SET_SLIDER, "How loud the music is.", ""},
    {"One Sound at a Time", "onesound", SET_SWITCH, "A new sound stops the last one.",
     "You hear shots and voices together."}
};

static const setting_t gameplaysettings[] = {
    {"Map", "map", SET_SWITCH, "", "There is no map, like in 1992."},
    {"Counter", "counter", SET_SWITCH, "Kills, secrets and treasure on screen.", "They appear only after a floor."},
    {"Easier Pickups", "easypickups", SET_SWITCH, "You take an item when you touch it.", "You must also look at it, like in 1992."},
    {"Wall Bump Sound", "bumpsound", SET_SWITCH, "You hear it when you walk into a wall.", "Walking into a wall is silent."}
};

static CP_itemtype DisplayMenu[lengthof(displaysettings)], VolumeMenu[lengthof(volumesettings)],
    GameplayMenu[lengthof(gameplaysettings)];

static settingscreen_t settingscreens[] = {
    {"Display", displaysettings, DisplayMenu, { 64, CTL_Y, lengthof(displaysettings), 0, SET_INDENT }},
    {"Volume", volumesettings, VolumeMenu, { 48, CTL_Y, lengthof(volumesettings), 0, SET_INDENT }},
    {"Gameplay", gameplaysettings, GameplayMenu, { 64, CTL_Y, lengthof(gameplaysettings), 0, SET_INDENT }}
};
static settingscreen_t *settingscreen;          // the one that is open

static int *
SettingValue (const setting_t &setting)
{
    static const struct { const char *key; int *value; } values[] = {
        {"widescreen", &port_widescreen}, {"smooth", &port_smooth}, {"soundvolume", &port_soundvolume},
        {"musicvolume", &port_musicvolume}, {"onesound", &port_onesound}, {"map", &port_map},
        {"counter", &port_counter}, {"easypickups", &port_easypickups}, {"bumpsound", &port_bumpsound}
    };

    for (size_t i = 0; i < lengthof(values); i++)
        if (!strcmp (values[i].key, setting.key))
            return values[i].value;
    return NULL;
}

static boolean
SettingOn (const setting_t &setting)
{
    const int *const value = SettingValue (setting);

    return value ? *value != 0 : fullscreen;
}

// The settings file allows the steps between as well.
static int
CurrentDetail (void)
{
    int i = lengthof(details) - 1;

    while (i > 0 && details[i].scale > scaleFactor)
        i--;
    return i;
}

static void
DrawSettingHelp (int which)
{
    const setting_t &setting = settingscreen->settings[which];
    const boolean pad = IN_PadActive ();
    char on[80], off[80];

    if (setting.kind == SET_DETAIL)
    {
        DrawHelp (details[CurrentDetail ()].help, pad ? "Press " PAD_A " for the next one." : "Press Enter for the next one.", true, false);
        return;
    }
    if (setting.kind == SET_SLIDER)
    {
        DrawHelp (setting.on, pad ? "Left and right change it." : "The left and right arrows change it.", true, false);
        return;
    }

    const char *text = setting.on;
    if (!strcmp (setting.key, "map"))
        text = pad ? "Press \xec to see a map." : "Press Tab to see a map.";
    snprintf (on, sizeof(on), "On: %s", text);
    snprintf (off, sizeof(off), "Off: %s", setting.off);
    DrawHelp (on, off, true, false);
}

static void
DrawSettingValue (int which)
{
    const setting_t &setting = settingscreen->settings[which];
    const int y = CTL_Y + which * 13;

    if (setting.kind == SET_SWITCH)
        VWB_DrawPic (settingscreen->items.x + SET_LAMP, y + 2, SettingOn (setting) ? C_SELECTEDPIC : C_NOTSELECTEDPIC);
    else if (setting.kind == SET_SLIDER)
    {
        // Like the one for the mouse
        const int left = SET_BARX + *SettingValue (setting) * (SET_BARW - 12) / 100;

        VWB_Bar (SET_BARX, y + 2, SET_BARW, 9, TEXTCOLOR);
        DrawOutline (SET_BARX, y + 2, SET_BARW, 9, 0, HIGHLIGHT);
        DrawOutline (left, y + 2, 12, 9, 0, READCOLOR);
        VWB_Bar (left + 1, y + 3, 11, 8, READHCOLOR);
    }
}

static boolean
SettingsItems (const CP_iteminfo *items)
{
    return settingscreen && items == &settingscreen->items;
}

// Called by HandleMenu while left or right is held
static void
MoveSlider (int which, int direction)
{
    const setting_t &setting = settingscreen->settings[which];
    int *const value = SettingValue (setting);

    if (setting.kind != SET_SLIDER || *value + direction * 10 < 0 || *value + direction * 10 > 100)
        return;

    *value += direction * 10;
    Port_SaveSetting (setting.key, *value);
    DrawSettingValue (which);
    SD_PlaySound (MOVEGUN1SND);
    VW_UpdateScreen ();
    TicDelay (12);
}

static void
DrawSettingScreen (void)
{
    CP_iteminfo &items = settingscreen->items;

    DrawExtraScreen (settingscreen->title, SET_TITLEY, CTL_X - 8, CTL_Y - 5, CTL_W, items.amount * 13 + 8);
    DrawWindow (CTL_X - 8, SET_HELPY, CTL_W, SET_HELPH, BKGDCOLOR);

    for (int i = 0; i < items.amount; i++)
    {
        const setting_t &setting = settingscreen->settings[i];

        settingscreen->menu[i].active = 1;
        if (setting.kind == SET_DETAIL)
            snprintf (settingscreen->menu[i].string, sizeof(settingscreen->menu[i].string), "%s: %s",
                      setting.title, details[CurrentDetail ()].name);
        else
            strcpy (settingscreen->menu[i].string, setting.title);
    }
    DrawMenu (&items, settingscreen->menu);
    for (int i = 0; i < items.amount; i++)
        DrawSettingValue (i);

    DrawMenuGun (&items);
    DrawSettingHelp (items.curpos);
    VW_UpdateScreen ();
}

static void
RunSettingScreen (int screen)
{
    int which;

    settingscreen = &settingscreens[screen];
    CA_CacheGrChunk (STARTFONT);
    DrawSettingScreen ();
    MenuFadeIn ();
    WaitKeyUp ();

    while ((which = HandleMenu (&settingscreen->items, settingscreen->menu, DrawSettingHelp)) >= 0)
    {
        const setting_t &setting = settingscreen->settings[which];

        if (setting.kind == SET_SLIDER)
            continue;
        if (setting.kind == SET_DETAIL)
        {
            port_scale = details[(CurrentDetail () + 1) % lengthof(details)].scale;
            VL_SetResolution (port_scale);
            Port_SaveSetting (setting.key, port_scale);
        }
        else if (!strcmp (setting.key, "fullscreen"))
        {
            IN_ToggleFullScreen ();
            Port_SaveSetting (setting.key, fullscreen);
        }
        else
        {
            int *const value = SettingValue (setting);

            *value = !*value;
            Port_SaveSetting (setting.key, *value);
            if (value == &port_counter)
                counterhidden = false;
            if (value == &port_widescreen)
                VL_SetResolution (scaleFactor);
        }
        DrawSettingScreen ();
        ShootSnd ();
        WaitKeyUp ();
    }

    MenuFadeOut ();
    settingscreen = NULL;
}

static int
CP_Display (int)
{
    RunSettingScreen (0);
    return 0;
}

static int
CP_Volume (int)
{
    RunSettingScreen (1);
    return 0;
}

static int
CP_Gameplay (int)
{
    RunSettingScreen (2);
    return 0;
}

// Change View is the first one if it had to give up its place in the main menu.
static CP_itemtype SetMenu[] = {
    {1, STR_CV, CP_ChangeView},
    {1, "Display", CP_Display},
    {1, "Volume", CP_Volume},
    {1, "Gameplay", CP_Gameplay}
};

static CP_iteminfo SetItems = { MENU_X + 24, CTL_Y, lengthof(SetMenu) - 1, 0, 24 };

static void
DrawSettingsHelp (int which)
{
    static const char *const help[][2] = {
        {"The size of the picture on the screen.", ""},
        {"Detail, fullscreen, widescreen and", "smooth motion."},
        {"How loud the effects and the music are.", ""},
        {"Map, counter, easier pickups and", "the sound of walls."}
    };
    const char *const *const lines = help[which + (HaveHelpText () ? 0 : 1)];

    DrawHelp (lines[0], lines[1], true, true);
}

static void
DrawSettingsMenu (void)
{
    DrawExtraScreen ("Settings", SET_TITLEY, MENU_X - 8, CTL_Y - 5, MENU_W, 13 * SetItems.amount + 8);
    DrawWindow (CTL_X - 8, SET_HELPY, CTL_W, SET_HELPH, BKGDCOLOR);
    DrawMenu (&SetItems, &SetMenu[HaveHelpText () ? 0 : 1]);
    DrawSettingsHelp (SetItems.curpos);
    VW_UpdateScreen ();
}

int
CP_Settings (int)
{
    // Spear of Destiny keeps these with the graphics of other menus.
    CA_CacheGrChunk (C_SELECTEDPIC);
    CA_CacheGrChunk (C_NOTSELECTEDPIC);
    CA_CacheGrChunk (STARTFONT);

    // HandleMenu runs the chosen screen and fades out before it.
    do
    {
        DrawSettingsMenu ();
        MenuFadeIn ();
        WaitKeyUp ();
    }
    while (HandleMenu (&SetItems, &SetMenu[HaveHelpText () ? 0 : 1], DrawSettingsHelp) >= 0);
    MenuFadeOut ();

    if (gamelayout->spear)
    {
        UNCACHEGRCHUNK (C_SELECTEDPIC);
        UNCACHEGRCHUNK (C_NOTSELECTEDPIC);
    }
    return 0;
}


////////////////////////////////////////////////////////////////////
//
// CONTROLLER OPTIONS AND STICK TEST
//
////////////////////////////////////////////////////////////////////
#define PAD_Y       72
#define PAD_ROW     14
#define PAD_BARX    148
#define PAD_BARW    146
#define PAD_TESTY   152

enum { PAD_TURN, PAD_DEADZONE, PAD_RUMBLE, PAD_STICKS, NUMPADOPTIONS };

static const struct
{
    const char *title, *key;
    int *value, low, high, step;
} padoptions[NUMPADOPTIONS] = {
    {"Turn Speed", "turnspeed", &port_turnspeed, 1, 10, 1},
    {"Dead Zone", "deadzone", &port_deadzone, 6, 60, 6},
    {"Vibration", "rumble", &port_rumble, 0, 100, 10},
    {"Sticks", "sticks", &port_sticks, STICKS_MODERN, STICKS_CLASSIC, 1}
};

static void
DrawStickTest (int right, int x)
{
    const float radius = 20;
    float sx, sy;

    // 1.2 times as high as wide pixels
    VWB_Bar (x - 22, PAD_TESTY - 19, 45, 39, 0);
    for (int i = 0; i < 48; i++)
    {
        const float a = i * (float) M_PI / 24, dead = radius * port_deadzone / 100;

        VWB_Plot (x + (int) lroundf (cosf (a) * radius), PAD_TESTY + (int) lroundf (sinf (a) * radius / 1.2f), TEXTCOLOR);
        VWB_Plot (x + (int) lroundf (cosf (a) * dead), PAD_TESTY + (int) lroundf (sinf (a) * dead / 1.2f), DEACTIVE);
    }

    IN_GetRawStick (right, &sx, &sy);
    const float length = sqrtf (sx * sx + sy * sy);
    if (length > 1)
        sx /= length, sy /= length;
    VWB_Bar (x - 1 + (int) lroundf (sx * radius), PAD_TESTY - 1 + (int) lroundf (sy * radius / 1.2f), 3, 3,
             length * 100 > port_deadzone ? READHCOLOR : TEXTCOLOR);
}

static void
DrawPadOptions (int selected)
{
    static const char *const layouts[] = { "Move / Turn", "Turn / Move", "Classic" };

    for (int i = 0; i < NUMPADOPTIONS; i++)
    {
        const int y = PAD_Y + i * PAD_ROW;

        VWB_Bar (12, y, 296, PAD_ROW, BKGDCOLOR);
        SETFONTCOLOR (i == selected ? HIGHLIGHT : TEXTCOLOR, BKGDCOLOR);
        PrintX = 44;
        PrintY = y;
        US_Print (padoptions[i].title);

        if (i == PAD_STICKS)
        {
            PrintX = PAD_BARX;
            PrintY = y;
            US_Print (layouts[port_sticks]);
            continue;
        }
        const int fill = (*padoptions[i].value - padoptions[i].low) * (PAD_BARW - 12)
                         / (padoptions[i].high - padoptions[i].low);
        VWB_Bar (PAD_BARX, y + 2, PAD_BARW, 9, TEXTCOLOR);
        DrawOutline (PAD_BARX, y + 2, PAD_BARW, 9, 0, HIGHLIGHT);
        DrawOutline (PAD_BARX + fill, y + 2, 12, 9, 0, READCOLOR);
        VWB_Bar (PAD_BARX + fill + 1, y + 3, 11, 8, READHCOLOR);
    }
    VWB_DrawPic (16, PAD_Y + selected * PAD_ROW - 1, C_CURSOR1PIC);
}

int
CP_PadOptions (int)
{
    static int selected;
    ControlInfo ci;

    // Spear of Destiny has the title in another group of graphics.
    CA_CacheGrChunk (C_OPTIONSPIC);
    DrawExtraScreen ("Controller", PAD_Y - 20, 8, PAD_Y - 5, 304, 184 - PAD_Y);
    DrawPadOptions (selected);
    PrintY = PAD_TESTY - 6;
    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    PrintX = 24;
    US_Print ("Left");
    PrintX = 172;
    US_Print ("Right");
    DrawStickTest (0, 100);
    DrawStickTest (1, 256);
    VW_UpdateScreen ();
    MenuFadeIn ();
    WaitKeyUp ();

    // The sticks are for the test here, the cursor moves with the directional pad.
    IN_StickMenus = false;
    while (1)
    {
        DrawStickTest (0, 100);
        DrawStickTest (1, 256);
        VWB_RefreshFooter ();
        VW_UpdateScreen ();
        SDL_Delay (5);
        ReadAnyControl (&ci);

        if (ci.button1 || Keyboard[sc_Escape])
            break;

        int change = ci.dir == dir_East ? 1 : ci.dir == dir_West ? -1 : 0;
        const boolean confirm = ci.button0 || Keyboard[sc_Enter];

        if (ci.dir == dir_North || ci.dir == dir_South)
        {
            selected = (selected + (ci.dir == dir_South ? 1 : NUMPADOPTIONS - 1)) % NUMPADOPTIONS;
            DrawPadOptions (selected);
            SD_PlaySound (MOVEGUN1SND);
            TicDelay (20);
        }
        else if (change || confirm)
        {
            int *const value = padoptions[selected].value;
            const int old = *value, low = padoptions[selected].low, high = padoptions[selected].high;

            *value += (change ? change : 1) * padoptions[selected].step;
            if (selected == PAD_STICKS)
                *value = (*value + STICKS_CLASSIC + 1) % (STICKS_CLASSIC + 1);
            else
                *value = *value < low ? low : *value > high ? high : *value;

            if (*value != old)
            {
                Port_SaveSetting (padoptions[selected].key, *value);
                DrawPadOptions (selected);
                SD_PlaySound (MOVEGUN1SND);
                if (selected == PAD_RUMBLE)
                    IN_Rumble (65, 75, 250);
            }
            if (confirm)
                WaitKeyUp ();
            else
                TicDelay (12);
        }
    }
    IN_StickMenus = true;

    SD_PlaySound (ESCPRESSEDSND);
    WaitKeyUp ();
    MenuFadeOut ();
    if (gamelayout->spear)
        UNCACHEGRCHUNK (C_OPTIONSPIC);
    return 0;
}


////////////////////////////////////////////////////////////////////
//
// QUIT THIS INFERNAL GAME!
//
////////////////////////////////////////////////////////////////////
int
CP_Quit (int)
{
    if (Confirm (endStrings[US_RndT () & (0x7 + (US_RndT () & 1))]))
    {
        VW_UpdateScreen ();
        SD_MusicOff ();
        SD_StopSound ();
        MenuFadeOut ();
        Quit (NULL);
    }

    DrawMainMenu ();
    return 0;
}


////////////////////////////////////////////////////////////////////
//
// HANDLE INTRO SCREEN (SYSTEM CONFIG)
//
////////////////////////////////////////////////////////////////////
void
IntroScreen (void)
{
#define MAINCOLOR       (gamelayout->spear ? 0x4f : 0x6c)
#define EMSCOLOR        (gamelayout->spear ? 0x4f : 0x6c)
#define XMSCOLOR        (gamelayout->spear ? 0x4f : 0x6c)
#define FILLCOLOR       14

//      long memory;
//      long emshere,xmshere;
    int i;
/*      int ems[10]={100,200,300,400,500,600,700,800,900,1000},
                xms[10]={100,200,300,400,500,600,700,800,900,1000};
        int main[10]={32,64,96,128,160,192,224,256,288,320};*/


    //
    // DRAW MAIN MEMORY
    //
#ifdef ABCAUS
    memory = (1023l + mminfo.nearheap + mminfo.farheap) / 1024l;
    for (i = 0; i < 10; i++)
        if (memory >= main[i])
            VWB_Bar (49, 163 - 8 * i, 6, 5, MAINCOLOR - i);

    //
    // DRAW EMS MEMORY
    //
    if (EMSPresent)
    {
        emshere = 4l * EMSPagesAvail;
        for (i = 0; i < 10; i++)
            if (emshere >= ems[i])
                VWB_Bar (89, 163 - 8 * i, 6, 5, EMSCOLOR - i);
    }

    //
    // DRAW XMS MEMORY
    //
    if (XMSPresent)
    {
        xmshere = 4l * XMSPagesAvail;
        for (i = 0; i < 10; i++)
            if (xmshere >= xms[i])
                VWB_Bar (129, 163 - 8 * i, 6, 5, XMSCOLOR - i);
    }
#else
    for (i = 0; i < 10; i++)
        VWB_Bar (49, 163 - 8 * i, 6, 5, MAINCOLOR - i);
    for (i = 0; i < 10; i++)
        VWB_Bar (89, 163 - 8 * i, 6, 5, EMSCOLOR - i);
    for (i = 0; i < 10; i++)
        VWB_Bar (129, 163 - 8 * i, 6, 5, XMSCOLOR - i);
#endif


    //
    // FILL BOXES
    //
    if (MousePresent)
        VWB_Bar (164, 82, 12, 2, FILLCOLOR);

    if (IN_JoyPresent())
        VWB_Bar (164, 105, 12, 2, FILLCOLOR);

    if (AdLibPresent && !SoundBlasterPresent)
        VWB_Bar (164, 128, 12, 2, FILLCOLOR);

    if (SoundBlasterPresent)
        VWB_Bar (164, 151, 12, 2, FILLCOLOR);

//    if (SoundSourcePresent)
//        VWB_Bar (164, 174, 12, 2, FILLCOLOR);
}


////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////
//
// SUPPORT ROUTINES
//
////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////
//
// Clear Menu screens to dark red
//
////////////////////////////////////////////////////////////////////
void
ClearMScreen (void)
{
    footerstate = -1;
    footeractions = 0;
    if (!gamelayout->spear)
    {
        VWB_Bar (0, 0, 320, 200, BORDCOLOR);
    }
    else
    {
        VWB_DrawPic (0, 0, C_BACKDROPPIC);
    }
}


////////////////////////////////////////////////////////////////////
//
// Un/Cache a LUMP of graphics
//
////////////////////////////////////////////////////////////////////
void
CacheLump (int lump)
{
    const short *const list = gamelayout->lumps[lump];

    if (list)
        for (const short *i = list; *i != -1; i++)
            CA_CacheGrChunk (*i);
}


void
UnCacheLump (int lump)
{
    const short *const list = gamelayout->lumps[lump];

    if (list)
        for (const short *i = list; *i != -1; i++)
            if (grsegs[*i])
                UNCACHEGRCHUNK (*i);
}


////////////////////////////////////////////////////////////////////
//
// Draw a window for a menu
//
////////////////////////////////////////////////////////////////////
void
DrawWindow (int x, int y, int w, int h, int wcolor)
{
    VWB_Bar (x, y, w, h, wcolor);
    DrawOutline (x, y, w, h, BORD2COLOR, DEACTIVE);
}


void
DrawOutline (int x, int y, int w, int h, int color1, int color2)
{
    VWB_Hlin (x, x + w, y, color2);
    VWB_Vlin (y, y + h, x, color2);
    VWB_Hlin (x, x + w, y + h, color1);
    VWB_Vlin (y, y + h, x + w, color1);
}


////////////////////////////////////////////////////////////////////
//
// Setup Control Panel stuff - graphics, etc.
//
////////////////////////////////////////////////////////////////////
void
SetupControlPanel (void)
{
    //
    // CACHE GRAPHICS & SOUNDS
    //
    CA_CacheGrChunk (STARTFONT + 1);
    CacheLump (gamelayout->spear ? LUMP_BACKDROP : LUMP_CONTROLS);

    SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
    fontnumber = 1;
    WindowH = 200;
    if(screenHeight % 200 != 0)
        VL_ClearScreen(0);

    if (!ingame)
        CA_LoadAllSounds ();
    else
        MainMenu[savegame].active = 1;

    menuactive = true;
    IN_UpdateGrab();
}

////////////////////////////////////////////////////////////////////
//
// SEE WHICH SAVE GAME FILES ARE AVAILABLE & READ STRING IN
//
////////////////////////////////////////////////////////////////////
void SetupSaveGames()
{
    char name[13];
    char savepath[300];

    strcpy(name, SaveName);
    for(int i = 0; i < 10; i++)
    {
        name[7] = '0' + i;
            if(configdir[0])
                snprintf(savepath, sizeof(savepath), "%s/%s", configdir, name);
            else
                strcpy(savepath, name);

            const int handle = open(savepath, O_RDONLY | O_BINARY);
            if(handle >= 0)
            {
                char temp[32];

                SaveGamesAvail[i] = 1;
                if (read(handle, temp, 32) < 0)
                {
                    SaveGamesAvail[i] = 0;
                    close(handle);
                    continue;
                }
                close(handle);
                SaveGameQuick[i] = QuickNumber(temp);
                temp[31] = '\0';
                strcpy(&SaveGameNames[i][0], temp);
            }
    }
}

////////////////////////////////////////////////////////////////////
//
// Clean up all the Control Panel stuff
//
////////////////////////////////////////////////////////////////////
void
CleanupControlPanel (void)
{
    UnCacheLump (gamelayout->spear ? LUMP_BACKDROP : LUMP_CONTROLS);

    fontnumber = 0;

    menuactive = false;
}


////////////////////////////////////////////////////////////////////
//
// Handle moving gun around a menu
//
////////////////////////////////////////////////////////////////////
int
HandleMenu (CP_iteminfo * item_i, CP_itemtype * items, void (*routine) (int w))
{
    char key;
    static int redrawitem = 1, lastitem = -1;
    int i, x, y, basey, exit, which, shape;
    int32_t lastBlinkTime, timer;
    ControlInfo ci;
    // A button that is still held does not count.
    int held = IN_JoyButtons ();
    boolean padhints = IN_PadActive ();


    which = item_i->curpos;
    x = item_i->x & -8;
    basey = item_i->y - 2;
    y = basey + which * 13;

    VWB_DrawPic (x, y, C_CURSOR1PIC);
    SetTextColor (items + which, 1);
    if (redrawitem)
    {
        PrintX = item_i->x + item_i->indent;
        PrintY = item_i->y + which * 13;
        US_Print ((items + which)->string);
    }
    //
    // CALL CUSTOM ROUTINE IF IT IS NEEDED
    //
    if (routine)
        routine (which);
    VW_UpdateScreen ();

    shape = C_CURSOR1PIC;
    timer = 8;
    exit = 0;
    lastBlinkTime = GetTimeCount ();
    IN_ClearKeysDown ();


    do
    {
        //
        // CHANGE GUN SHAPE
        //
        if ((int32_t)GetTimeCount () - lastBlinkTime > timer)
        {
            lastBlinkTime = GetTimeCount ();
            if (shape == C_CURSOR1PIC)
            {
                shape = C_CURSOR2PIC;
                timer = 8;
            }
            else
            {
                shape = C_CURSOR1PIC;
                timer = 70;
            }
            VWB_DrawPic (x, y, shape);
            if (routine)
                routine (which);
            VW_UpdateScreen ();
        }
        else SDL_Delay(5);

        CheckPause ();
        VWB_RefreshFooter ();

        const int now = IN_JoyButtons ();
        const int pressed = now & ~held;

        held = now;
        if (item_i == &LSItems && SaveGamesAvail[which])
        {
            const boolean remove = Keyboard[sc_Delete] || (pressed & (1 << 2));

            if (remove || Keyboard[sc_R] || (pressed & (1 << 3)))
            {
                item_i->curpos = which;
                return remove ? MENU_DELETE : MENU_RENAME;
            }
        }
        if (item_i == &MainItems)
        {
            if (padhints != IN_PadActive ())
            {
                padhints = !padhints;
                DrawMainMenu ();
                item_i->curpos = which;
                DrawMenu (item_i, items);
                VWB_Bar (x, item_i->y + backtodemo * 13 - 2, 25, 16, BKGDCOLOR);
                VWB_DrawPic (x, y, C_CURSOR1PIC);
                VW_UpdateScreen ();
            }

            // Left loads and right saves, like in Doom + Doom II
            if ((pressed & (1 << 4)) && QuickSaveExists ())
                return MENU_QUICKLOAD;
            if ((pressed & (1 << 5)) && MainMenu[savegame].active)
                return MENU_QUICKSAVE;
        }

        //
        // SEE IF ANY KEYS ARE PRESSED FOR INITIAL CHAR FINDING
        //
        key = LastASCII;
        if (key)
        {
            int ok = 0;

            if (key >= 'a')
                key -= 'a' - 'A';

            for (i = which + 1; i < item_i->amount; i++)
                if ((items + i)->active && (items + i)->string[0] == key)
                {
                    EraseGun (item_i, items, x, y, which);
                    which = i;
                    DrawGun (item_i, items, x, &y, which, basey, routine);
                    ok = 1;
                    IN_ClearKeysDown ();
                    break;
                }

            //
            // DIDN'T FIND A MATCH FIRST TIME THRU. CHECK AGAIN.
            //
            if (!ok)
            {
                for (i = 0; i < which; i++)
                    if ((items + i)->active && (items + i)->string[0] == key)
                    {
                        EraseGun (item_i, items, x, y, which);
                        which = i;
                        DrawGun (item_i, items, x, &y, which, basey, routine);
                        IN_ClearKeysDown ();
                        break;
                    }
            }
        }

        //
        // GET INPUT
        //
        ReadAnyControl (&ci);
        if (SettingsItems (item_i) && (ci.dir == dir_East || ci.dir == dir_West))
            MoveSlider (which, ci.dir == dir_East ? 1 : -1);
        switch (ci.dir)
        {
                ////////////////////////////////////////////////
                //
                // MOVE UP
                //
            case dir_North:

                EraseGun (item_i, items, x, y, which);

                //
                // ANIMATE HALF-STEP
                //
                if (which && (items + which - 1)->active)
                {
                    y -= 6;
                    DrawHalfStep (x, y);
                }

                //
                // MOVE TO NEXT AVAILABLE SPOT
                //
                do
                {
                    if (!which)
                        which = item_i->amount - 1;
                    else
                        which--;
                }
                while (!(items + which)->active);

                DrawGun (item_i, items, x, &y, which, basey, routine);
                //
                // WAIT FOR BUTTON-UP OR DELAY NEXT MOVE
                //
                TicDelay (20);
                break;

                ////////////////////////////////////////////////
                //
                // MOVE DOWN
                //
            case dir_South:

                EraseGun (item_i, items, x, y, which);
                //
                // ANIMATE HALF-STEP
                //
                if (which != item_i->amount - 1 && (items + which + 1)->active)
                {
                    y += 6;
                    DrawHalfStep (x, y);
                }

                do
                {
                    if (which == item_i->amount - 1)
                        which = 0;
                    else
                        which++;
                }
                while (!(items + which)->active);

                DrawGun (item_i, items, x, &y, which, basey, routine);

                //
                // WAIT FOR BUTTON-UP OR DELAY NEXT MOVE
                //
                TicDelay (20);
                break;

            default:
                break;
        }

        if (ci.button0 || Keyboard[sc_Space] || Keyboard[sc_Enter])
            exit = 1;

        if ((ci.button1 && !Keyboard[sc_Alt]) || Keyboard[sc_Escape])
        {
            exit = 2;
            menupadcancel = padcancel && !Keyboard[sc_Escape];
        }

    }
    while (!exit);


    IN_ClearKeysDown ();

    //
    // ERASE EVERYTHING
    //
    if (lastitem != which)
    {
        VWB_Bar (x - 1, y, 25, 16, BKGDCOLOR);
        PrintX = item_i->x + item_i->indent;
        PrintY = item_i->y + which * 13;
        US_Print ((items + which)->string);
        redrawitem = 1;
    }
    else
        redrawitem = 0;

    if (routine)
        routine (which);
    VW_UpdateScreen ();

    item_i->curpos = which;

    lastitem = which;
    switch (exit)
    {
        case 1:
            //
            // CALL THE ROUTINE
            //
            if ((items + which)->routine != NULL)
            {
                ShootSnd ();
                MenuFadeOut ();
                (items + which)->routine (0);
            }
            return which;

        case 2:
            SD_PlaySound (ESCPRESSEDSND);
            return -1;
    }

    return 0;                   // JUST TO SHUT UP THE ERROR MESSAGES!
}


//
// ERASE GUN & DE-HIGHLIGHT STRING
//
void
EraseGun (CP_iteminfo * item_i, CP_itemtype * items, int x, int y, int which)
{
    VWB_Bar (x - 1, y, 25, 16, BKGDCOLOR);
    SetTextColor (items + which, 0);

    PrintX = item_i->x + item_i->indent;
    PrintY = item_i->y + which * 13;
    US_Print ((items + which)->string);
    if (item_i == &MainItems)
        DrawQuickHints (-1);
    VW_UpdateScreen ();
}


//
// DRAW HALF STEP OF GUN TO NEXT POSITION
//
void
DrawHalfStep (int x, int y)
{
    VWB_DrawPic (x, y, C_CURSOR1PIC);
    VW_UpdateScreen ();
    SD_PlaySound (MOVEGUN1SND);
    SDL_Delay (8 * 100 / 7);
}


//
// DRAW GUN AT NEW POSITION
//
void
DrawGun (CP_iteminfo * item_i, CP_itemtype * items, int x, int *y, int which, int basey,
         void (*routine) (int w))
{
    VWB_Bar (x - 1, *y, 25, 16, BKGDCOLOR);
    *y = basey + which * 13;
    VWB_DrawPic (x, *y, C_CURSOR1PIC);
    SetTextColor (items + which, 1);

    PrintX = item_i->x + item_i->indent;
    PrintY = item_i->y + which * 13;
    US_Print ((items + which)->string);

    //
    // CALL CUSTOM ROUTINE IF IT IS NEEDED
    //
    if (routine)
        routine (which);
    VW_UpdateScreen ();
    SD_PlaySound (MOVEGUN2SND);
}

////////////////////////////////////////////////////////////////////
//
// DELAY FOR AN AMOUNT OF TICS OR UNTIL CONTROLS ARE INACTIVE
//
////////////////////////////////////////////////////////////////////
void
TicDelay (int count)
{
    ControlInfo ci;

    int32_t startTime = GetTimeCount ();
    do
    {
        SDL_Delay(5);
        ReadAnyControl (&ci);
    }
    while ((int32_t) GetTimeCount () - startTime < count && ci.dir != dir_None);
}


////////////////////////////////////////////////////////////////////
//
// Draw a menu
//
////////////////////////////////////////////////////////////////////
void
DrawMenu (CP_iteminfo * item_i, CP_itemtype * items)
{
    int i, which = item_i->curpos;


    WindowX = PrintX = item_i->x + item_i->indent;
    WindowY = PrintY = item_i->y;
    WindowW = 320;
    WindowH = 200;

    for (i = 0; i < item_i->amount; i++)
    {
        SetTextColor (items + i, which == i);

        PrintY = item_i->y + i * 13;
        if ((items + i)->active)
            US_Print ((items + i)->string);
        else
        {
            SETFONTCOLOR (DEACTIVE, BKGDCOLOR);
            US_Print ((items + i)->string);
            SETFONTCOLOR (TEXTCOLOR, BKGDCOLOR);
        }

        US_Print ("\n");
    }
}


////////////////////////////////////////////////////////////////////
//
// SET TEXT COLOR (HIGHLIGHT OR NO)
//
////////////////////////////////////////////////////////////////////
void
SetTextColor (CP_itemtype * items, int hlight)
{
    if (hlight)
    {
        SETFONTCOLOR (color_hlite[items->active], BKGDCOLOR);
    }
    else
    {
        SETFONTCOLOR (color_norml[items->active], BKGDCOLOR);
    }
}


////////////////////////////////////////////////////////////////////
//
// WAIT FOR CTRLKEY-UP OR BUTTON-UP
//
////////////////////////////////////////////////////////////////////
void
WaitKeyUp (void)
{
    ControlInfo ci;
    while (ReadAnyControl (&ci), ci.button0 |
           ci.button1 |
           ci.button2 | ci.button3 | Keyboard[sc_Space] | Keyboard[sc_Enter] | Keyboard[sc_Escape])
    {
        IN_WaitAndProcessEvents();
    }
}


////////////////////////////////////////////////////////////////////
//
// READ KEYBOARD, JOYSTICK AND MOUSE FOR INPUT
//
////////////////////////////////////////////////////////////////////
void
ReadAnyControl (ControlInfo * ci)
{
    int mouseactive = 0;

    IN_ReadControl (0, ci);

    padcancel = false;

    if (mouseenabled)
    {
        int mousex, mousey, buttons;
        buttons = GetRelativeMouseState(&mousex, &mousey);
        int middlePressed = buttons & SDL_BUTTON_MASK(SDL_BUTTON_MIDDLE);
        int rightPressed = buttons & SDL_BUTTON_MASK(SDL_BUTTON_RIGHT);
        buttons &= ~(SDL_BUTTON_MASK(SDL_BUTTON_MIDDLE) | SDL_BUTTON_MASK(SDL_BUTTON_RIGHT));
        if(middlePressed) buttons |= 1 << 2;
        if(rightPressed) buttons |= 1 << 1;

        if(mousey < -SENSITIVE)
        {
            ci->dir = dir_North;
            mouseactive = 1;
        }
        else if(mousey  > SENSITIVE)
        {
            ci->dir = dir_South;
            mouseactive = 1;
        }

        if(mousex < -SENSITIVE)
        {
            ci->dir = dir_West;
            mouseactive = 1;
        }
        else if(mousex > SENSITIVE)
        {
            ci->dir = dir_East;
            mouseactive = 1;
        }

        if (buttons)
        {
            ci->button0 = buttons & 1;
            ci->button1 = buttons & 2;
            ci->button2 = buttons & 4;
            ci->button3 = false;
            mouseactive = 1;
        }
    }

    if (joystickenabled && !mouseactive)
    {
        int jx, jy, jb;

        IN_GetJoyDelta (&jx, &jy);
        if (jy < -SENSITIVE)
            ci->dir = dir_North;
        else if (jy > SENSITIVE)
            ci->dir = dir_South;

        if (jx < -SENSITIVE)
            ci->dir = dir_West;
        else if (jx > SENSITIVE)
            ci->dir = dir_East;

        jb = IN_JoyButtons ();
        if (jb)
        {
            ci->button0 = jb & 1;           // A
            ci->button1 = (jb & 2) || (jb & (1 << 9)); // B or Start go back
            ci->button2 = jb & 4;           // X
            ci->button3 = jb & 8;
            padcancel = ci->button1;
        }
    }
}


////////////////////////////////////////////////////////////////////
//
// DRAW DIALOG AND CONFIRM YES OR NO TO QUESTION
//
////////////////////////////////////////////////////////////////////
static void DrawMessage (const char *string, boolean question);

int
Confirm (const char *string)
{
    int xit = 0;
    int whichsnd[2] = { ESCPRESSEDSND, SHOOTSND };
    ControlInfo ci;

    char prompt[160];

    PadPrompt (string, prompt, sizeof(prompt), IN_PadActive());
    DrawMessage (prompt, true);
    IN_ClearKeysDown ();
    WaitKeyUp ();

    do
    {
        ReadAnyControl(&ci);
        SDL_Delay(5);
    }
    while (!Keyboard[sc_Y] && !Keyboard[sc_N] && !Keyboard[sc_Escape] && !ci.button0 && !ci.button1);

    if (Keyboard[sc_Y] || ci.button0)
    {
        xit = 1;
        ShootSnd ();
    }

    IN_ClearKeysDown ();
    WaitKeyUp ();

    SD_PlaySound ((soundnames) whichsnd[xit]);

    return xit;
}


////////////////////////////////////////////////////////////////////
//
// PRINT A MESSAGE IN A WINDOW
//
////////////////////////////////////////////////////////////////////
// The answers are in the middle of the last line.
static void
DrawMessage (const char *string, boolean question)
{
    int h = 0, w = 0, mw = 0, i, len = (int) strlen(string);
    fontstruct *font;


    CA_CacheGrChunk (STARTFONT + 1);
    fontnumber = 1;
    void *p = grsegs[STARTFONT + fontnumber];
    font = (fontstruct *) p;
    h = font->height;
    for (i = 0; i < len; i++)
    {
        if (string[i] == '\n')
        {
            if (w > mw)
                mw = w;
            w = 0;
            h += font->height;
        }
        else
        {
            word cw, ch;
            const char single[2] = { string[i], 0 };
            VW_MeasurePropString (single, &cw, &ch);
            w += cw;
        }
    }

    const int lastw = w;
    if (w > mw)
        mw = w;

    PrintY = (WindowH / 2) - h / 2;
    PrintX = WindowX = 160 - mw / 2;

    DrawWindow (WindowX - 5, PrintY - 5, mw + 10, h + 10, TEXTCOLOR);
    DrawOutline (WindowX - 5, PrintY - 5, mw + 10, h + 10, 0, HIGHLIGHT);
    SETFONTCOLOR (0, TEXTCOLOR);

    const char *const last = strrchr (string, '\n');
    if (question && last != NULL && (IsPadGlyph (last[1]) || last[1] == '['))
    {
        const std::string text (string, last + 1 - string);

        US_Print (text.c_str());
        PrintX = 160 - lastw / 2;
        US_Print (last + 1);
    }
    else
        US_Print (string);
    VW_UpdateScreen ();
}

void
Message (const char *string)
{
    DrawMessage (string, false);
}

////////////////////////////////////////////////////////////////////
//
// THIS MAY BE FIXED A LITTLE LATER...
//
////////////////////////////////////////////////////////////////////
static int lastmusic;

int
StartCPMusic (int song)
{
    int lastoffs;

    lastmusic = song;
    lastoffs = SD_MusicOff ();
    UNCACHEAUDIOCHUNK (STARTMUSIC + lastmusic);

    SD_StartMusic(STARTMUSIC + song);
    return lastoffs;
}

void
FreeMusic (void)
{
    UNCACHEAUDIOCHUNK (STARTMUSIC + lastmusic);
}


///////////////////////////////////////////////////////////////////////////
//
//      IN_GetScanName() - Returns a string containing the name of the
//              specified scan code
//
///////////////////////////////////////////////////////////////////////////
const char *
IN_GetScanName (ScanCode scan)
{
/*    const char **p;
    ScanCode *s;

    for (s = ExtScanCodes, p = ExtScanNames; *s; p++, s++)
        if (*s == scan)
            return (*p);*/

    std::unordered_map<ScanCode, const char*>::iterator it = ScanNames.find(scan);
    if (it == ScanNames.end())
    {
        return "?";
    }
    return it->second;
}


///////////////////////////////////////////////////////////////////////////
//
// CHECK FOR PAUSE KEY (FOR MUSIC ONLY)
//
///////////////////////////////////////////////////////////////////////////
void
CheckPause (void)
{
    if (Paused)
    {
        switch (SoundStatus)
        {
            case 0:
                SD_MusicOn ();
                break;
            case 1:
                SD_MusicOff ();
                break;
        }

        SoundStatus ^= 1;
        VW_WaitVBL (3);
        IN_ClearKeysDown ();
        Paused = false;
    }
}


///////////////////////////////////////////////////////////////////////////
//
// DRAW GUN CURSOR AT CORRECT POSITION IN MENU
//
///////////////////////////////////////////////////////////////////////////
void
DrawMenuGun (CP_iteminfo * iteminfo)
{
    int x, y;


    x = iteminfo->x;
    y = iteminfo->y + iteminfo->curpos * 13 - 2;
    VWB_DrawPic (x, y, C_CURSOR1PIC);
}


///////////////////////////////////////////////////////////////////////////
//
// DRAW SCREEN TITLE STRIPES
//
///////////////////////////////////////////////////////////////////////////
void
DrawStripes (int y)
{
    if (PROTOMARCH)
        return;                 // in the main menu only
    if (!gamelayout->spear)
    {
        VWB_Bar (0, y, 320, 24, 0);
        VWB_Hlin (0, 319, y + 22, STRIPE);
    }
    else
    {
        VWB_Bar (0, y, 320, 22, 0);
        VWB_Hlin (0, 319, y + 23, 0);
    }
}

void
ShootSnd (void)
{
    SD_PlaySound (SHOOTSND);
}


///////////////////////////////////////////////////////////////////////////
//
// CHECK FOR EPISODES
//
///////////////////////////////////////////////////////////////////////////
extern const char *param_game;

// Returns the size of the data file name.ext, or -1 if it does not exist.
static long datafilesize (const char *name, const char *ext)
{
    char *const path = DataFilePath(name, ext);
    struct stat statbuf;
    const long size = stat(path, &statbuf) ? -1 : (long) statbuf.st_size;

    free(path);
    return size;
}

// Fills in the layout of the data files with this extension in datadir. The releases that share an
// extension are told apart by the number of pictures and sprites. Returns false if the version is unknown,
// the prototypes and modified games for example, the layout is the most similar one then.
static bool FindGameLayout (const char *name, gamelayout_t *layout)
{
    const bool threeepisodes = !strcmp(name, "wl3");
    const long numoffsets = datafilesize("vgahead.", mission && !strcmp(name, "sod") ? Mission_Graphics() : name) / 3;
    int match = -1, first = -1;

    for (int i = 0; i < NUMLAYOUTS; i++)
    {
        const int missing = threeepisodes ? 3 : gamelayouts[i].upload ? 5 : 0;      // texts of the episodes

        // The first three episodes have the layouts of all six
        if (strcmp(gamelayouts[i].ext, threeepisodes ? "wl6" : name) || (threeepisodes && gamelayouts[i].goodtimes))
            continue;
        if (first < 0)
            first = i;
        if (match < 0 && numoffsets == gamelayouts[i].numchunks + 1 - missing)
            match = i;
    }
    *layout = gamelayouts[match < 0 ? first : match];
    if (layout->spear)
        return match >= 0;

    // The number of sprites and sounds
    word pages[3] = { 0, 0, 0 };
    char *const path = DataFilePath("vswap.", name);
    if (FILE *const file = fopen(path, "rb"))
    {
        if (fread(pages, sizeof(pages), 1, file) != 1)
            pages[2] = 0;
        fclose(file);
    }
    free(path);

    const int numsprites = pages[2] - pages[1];

    // The last map after the six episodes
    if (!strcmp(name, "wl6"))
    {
        int32_t offset = 0;
        char *const head = DataFilePath("maphead.", name);

        if (FILE *const file = fopen(head, "rb"))
        {
            if (fseek(file, 2 + 4 * (60 + ROTTLEVELS - 1), SEEK_SET) || fread(&offset, 4, 1, file) != 1)
                offset = 0;
            fclose(file);
        }
        free(head);
        if (Rott_FindLayout (layout, numoffsets, offset > 0))
            match = 0;
    }
    if (numsprites == lengthof(sprinv_v11) && layout->numphysprites == 436)
    {
        layout->sprmap = sprmap_v11;
        layout->sprinv = sprinv_v11;
        layout->numphysprites = numsprites;
    }

    if (!strcmp(name, "wl1") && Proto_FindLayout (numoffsets, pages[1], numsprites, datafilesize("audiohed.", name) / 4, layout))
        return true;

    // The prototype of May 14 is like version 1.1 without the sounds of the rockets.
    if (threeepisodes && layout->apogee_1_1 && datafilesize("audiohed.", name) / 4 == 3 * 85 + layout->lastmusic + 1)
    {
        static short soundmap[LASTSOUND];

        memcpy(soundmap, layout->soundmap, sizeof(soundmap));
        soundmap[MISSILEFIRESND] = soundmap[MISSILEHITSND] = -1;
        layout->soundmap = soundmap;
        layout->lastsound = 85;
        layout->may92 = true;
        layout->desc = "Wolfenstein 3D, prototype of May 14, 1992";
    }

    return match >= 0 && numsprites == layout->numphysprites
           && datafilesize("audiohed.", name) / 4 == 3 * layout->lastsound + layout->lastmusic + 1;
}

// Returns true if the port can play the game files in datadir.
bool KnownDataVersion (const char *name)
{
    gamelayout_t layout;

    return FindGameLayout (name, &layout);
}

void
CheckForEpisodes (void)
{
    SetupConfigDir ();

    BuildDataDirList ();

    // The first game in the order of priority that has a complete set of game files wins.
    // Its data directory is the first one in the list that has this set.
    const char *name = NULL, *graphname = NULL;
    for (size_t i = 0; i < sizeof(gamenames) / sizeof(gamenames[0]) && name == NULL; i++)
    {
        const bool issod = !strcmp(gamenames[i], "sod");

        if (param_game && strcmp(param_game, gamenames[i]))
            continue;

        // The mission option only applies to Spear of Destiny
        if (param_mission > 0 && !issod)
            continue;

        if (issod)
        {
            graphname = Mission_Find(param_mission);
            if (graphname != NULL)
            {
                name = gamenames[i];
                strcpy (extension, Mission_Extension());
            }
            continue;
        }

        for (int d = 0; d < numdatadirs; d++)
        {
            if (DataSetComplete(datadirs[d], gamenames[i], gamenames[i]))
            {
                name = graphname = gamenames[i];
                datadir = datadirs[d];
                strcpy (extension, name);
                break;
            }
        }
    }

    if (!name)
    {
        char *const searched = DataDirListString ();

        if (param_game)
            Quit ("No complete data files found for \"%s\".\nSearched locations:%s", param_game, searched);
        else
            Quit ("No complete Wolfenstein 3-D or Spear of Destiny data files found.\nSearched locations:%s", searched);
    }

    printf("Data dir: %s (%s)\n", datadir, name);

    static gamelayout_t layout;
    if (!FindGameLayout (name, &layout) && !param_ignorenumchunks)
        Quit (name[0] != 'w' ? "This version of Spear of Destiny was modified and does not work."
              : "This version of Wolfenstein 3D is an early prototype or was modified.\n\nThe full versions 1.1 to 1.4, "
              "the shareware versions 1.0 to 1.4\nand the prototypes of March 12, March 14, April 13, April 16,\nMay 14 and May 30, 1992 and of Rise of the Triad are supported.");

    gamelayout = &layout;
    if (layout.may92)
        SetMay92States ();
    if (PROTO)
        Proto_Setup ();

    if (HaveHelpText ())
    {
        SetItems.amount++;
        MainMenu[changeview] = MainMenu[displaymenu];
        strcpy (MainMenu[displaymenu].string, "Read This!");
        MainMenu[displaymenu].routine = CP_ReadThis;
        MainMenu[displaymenu].active = 2;
    }
    if (PROTO)
    {
        strcpy (MainMenu[viewscores].string, "Ordering Info");
        MainMenu[viewscores].routine = CP_OrderInfo;
    }
    if (PROTOMARCH)
    {
        NewItems.amount = 3;
        NewItems.curpos = 1;
    }

    printf("Game layout: %s\n", gamelayout->desc);

    // Values that depend on the game version are filled in here.
    color_hlite[0] = color_norml[0] = DEACTIVE;
    for (int i = 0; i < 9; i++)
        strcpy (endStrings[i], PROTOMARCH ? "Are you sure you want\nto quit this great game?"
                               : gamelayout->spear ? spearendstrings[i] : wolfendstrings[i]);

    if (!strcmp(name, "wl6"))
    {
        NewEmenu[2].active =
            NewEmenu[4].active =
            NewEmenu[6].active =
            NewEmenu[8].active =
            NewEmenu[10].active =
            EpisodeSelect[1] =
            EpisodeSelect[2] = EpisodeSelect[3] = EpisodeSelect[4] = EpisodeSelect[5] = 1;
    }
    else if (!strcmp(name, "wl3"))
    {
        numEpisodesMissing = 3;
        NewEmenu[2].active = NewEmenu[4].active = EpisodeSelect[1] = EpisodeSelect[2] = 1;
    }
    else if (PROTO)
    {
        // Two more episodes were in the works
        if (!PROTOMARCH)
            NewEmenu[2].active = NewEmenu[4].active = EpisodeSelect[1] = EpisodeSelect[2] = 1;
    }
    else if (gamelayout->upload)
        numEpisodesMissing = 5;

    strcpy (graphext, graphname);
    strcpy (audioext, graphname);

    strcpy (saveextension, name);       // all missions share the saved games and the scores
    strcat (SaveName, saveextension);
    strcat (demoname, extension);

    if (!gamelayout->spear)
    {
        strcat (endfilename, extension);
    }
}
