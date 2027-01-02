// WL_PLAY.C

#include "wl_def.h"
#include "burger.h"
#include "port.h"
#include "smooth.h"
#include <math.h>


/*
=============================================================================

                                                 LOCAL CONSTANTS

=============================================================================
*/


/*
=============================================================================

                                                 GLOBAL VARIABLES

=============================================================================
*/

boolean madenoise;              // true when shooting or screaming

exit_t playstate;

static musicnames lastmusicchunk = (musicnames) 0;

int DebugOk;

objtype objlist[MAXACTORS];
objtype *newobj, *obj, *player, *lastobj, *objfreelist, *killerobj;

boolean noclip, ammocheat;
int godmode, singlestep, extravbls = 0;

byte tilemap[MAPSIZE][MAPSIZE]; // wall values only
byte spotvis[MAPSIZE][MAPSIZE];
objtype *actorat[MAPSIZE][MAPSIZE];

//
// replacing refresh manager
//
unsigned tics;

//
// control info
//
boolean mouseenabled, joystickenabled = true;
int dirscan[4] = { sc_UpArrow, sc_RightArrow, sc_DownArrow, sc_LeftArrow };
int buttonscan[NUMBUTTONS] = { sc_Control, sc_Alt, sc_RShift, sc_Space, sc_1, sc_2, sc_3, sc_4 };
int buttonmouse[4] = { bt_attack, bt_strafe, bt_use, bt_nobutton };

// Two sets of keys, the one of 1992 and a modern one. The player can change both, the config file has both.
controlset_t othercontrols = {
    { sc_W, sc_RightArrow, sc_S, sc_LeftArrow },
    { sc_Control, sc_None, sc_LShift, sc_E, sc_1, sc_2, sc_3, sc_4, KEYD_MWHEELDOWN, KEYD_MWHEELUP, sc_None, sc_None, sc_A, sc_D },
    { bt_attack, bt_nobutton, bt_nobutton, bt_nobutton }
};

void Controls_Swap (void)
{
    for (int i = 0; i < 4; i++)
        std::swap (dirscan[i], othercontrols.dir[i]);
    for (int i = 0; i < NUMBUTTONS; i++)
        std::swap (buttonscan[i], othercontrols.button[i]);
    for (int i = 0; i < 4; i++)
        std::swap (buttonmouse[i], othercontrols.mouse[i]);
}

boolean Controls_KeyUsed (int key)
{
    for (int i = 0; i < 4; i++)
        if (dirscan[i] == key)
            return true;
    for (int i = 0; i < NUMBUTTONS; i++)
        if (buttonscan[i] == key)
            return true;
    return false;
}

// Keys that do the same as the ones in the menu, as long as they have no other use
static boolean SecondKey (int key)
{
    return port_moderncontrols && Keyboard[key] && !Controls_KeyUsed (key);
}
int buttonjoy[32] = {
    // A, B, X, Y, LB, RB, LT, RT
    bt_use, bt_nobutton, bt_use, bt_nobutton, bt_prevweapon, bt_nextweapon, bt_nobutton, bt_attack,
    // Back, Start, LS, RS, Up, Right, Down, Left
    bt_pause, bt_esc, bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton,     // the last four: padkeys.cpp
    bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton,
    bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton, bt_nobutton
};

int viewsize;

boolean buttonheld[NUMBUTTONS];

boolean demorecord, demoplayback;
int8_t *demoptr, *lastdemoptr;
memptr demobuffer;

//
// current user input
//
int controlx, controly;         // range from -100 to 100 per tic
int controlstrafe;              // analog strafing of the pad, same range
boolean buttonstate[NUMBUTTONS];

int lastgamemusicoffset = 0;


//===========================================================================


void CenterWindow (word w, word h);
void InitObjList (void);
void RemoveObj (objtype * gone);
void PollControls (void);
int StopMusic (void);
void StartMusic (void);
void ContinueMusic (int offs);
void PlayLoop (void);

/*
=============================================================================

                                                 LOCAL VARIABLES

=============================================================================
*/



//
// LIST OF SONGS FOR EACH VERSION
//
static const int wolfsongs[] = {
    //
    // Episode One
    //
    GETTHEM_MUS,
    SEARCHN_MUS,
    POW_MUS,
    SUSPENSE_MUS,
    GETTHEM_MUS,
    SEARCHN_MUS,
    POW_MUS,
    SUSPENSE_MUS,

    WARMARCH_MUS,               // Boss level
    CORNER_MUS,                 // Secret level

    //
    // Episode Two
    //
    NAZI_OMI_MUS,
    PREGNANT_MUS,
    GOINGAFT_MUS,
    HEADACHE_MUS,
    NAZI_OMI_MUS,
    PREGNANT_MUS,
    HEADACHE_MUS,
    GOINGAFT_MUS,

    WARMARCH_MUS,               // Boss level
    DUNGEON_MUS,                // Secret level

    //
    // Episode Three
    //
    INTROCW3_MUS,
    NAZI_RAP_MUS,
    TWELFTH_MUS,
    ZEROHOUR_MUS,
    INTROCW3_MUS,
    NAZI_RAP_MUS,
    TWELFTH_MUS,
    ZEROHOUR_MUS,

    ULTIMATE_MUS,               // Boss level
    PACMAN_MUS,                 // Secret level

    //
    // Episode Four
    //
    GETTHEM_MUS,
    SEARCHN_MUS,
    POW_MUS,
    SUSPENSE_MUS,
    GETTHEM_MUS,
    SEARCHN_MUS,
    POW_MUS,
    SUSPENSE_MUS,

    WARMARCH_MUS,               // Boss level
    CORNER_MUS,                 // Secret level

    //
    // Episode Five
    //
    NAZI_OMI_MUS,
    PREGNANT_MUS,
    GOINGAFT_MUS,
    HEADACHE_MUS,
    NAZI_OMI_MUS,
    PREGNANT_MUS,
    HEADACHE_MUS,
    GOINGAFT_MUS,

    WARMARCH_MUS,               // Boss level
    DUNGEON_MUS,                // Secret level

    //
    // Episode Six
    //
    INTROCW3_MUS,
    NAZI_RAP_MUS,
    TWELFTH_MUS,
    ZEROHOUR_MUS,
    INTROCW3_MUS,
    NAZI_RAP_MUS,
    TWELFTH_MUS,
    ZEROHOUR_MUS,

    ULTIMATE_MUS,               // Boss level
    FUNKYOU_MUS                 // Secret level
};

static const int spearsongs[] = {

    //////////////////////////////////////////////////////////////
    //
    // SPEAR OF DESTINY TRACKS
    //
    //////////////////////////////////////////////////////////////
    XTIPTOE_MUS,
    XFUNKIE_MUS,
    XDEATH_MUS,
    XGETYOU_MUS,                // DON'T KNOW
    ULTIMATE_MUS,               // Trans Grösse

    DUNGEON_MUS,
    GOINGAFT_MUS,
    POW_MUS,
    TWELFTH_MUS,
    ULTIMATE_MUS,               // Barnacle Wilhelm BOSS

    NAZI_OMI_MUS,
    GETTHEM_MUS,
    SUSPENSE_MUS,
    SEARCHN_MUS,
    ZEROHOUR_MUS,
    ULTIMATE_MUS,               // Super Mutant BOSS

    XPUTIT_MUS,
    ULTIMATE_MUS,               // Death Knight BOSS

    XJAZNAZI_MUS,               // Secret level
    XFUNKIE_MUS,                // Secret level (DON'T KNOW)

    XEVIL_MUS                   // Angel of Death BOSS
};

#define songs (gamelayout->spear ? spearsongs : wolfsongs)


/*
=============================================================================

                               USER CONTROL

=============================================================================
*/

/*
===================
=
= PollKeyboardButtons
=
===================
*/

void PollKeyboardButtons (void)
{
    int i;

    for (i = 0; i < NUMBUTTONS; i++)
        if (Keyboard[buttonscan[i]])
            buttonstate[i] = true;

    if (SecondKey (sc_Space))
        buttonstate[bt_use] = true;
    if (SecondKey (sc_RShift))
        buttonstate[bt_run] = true;
}


/*
===================
=
= PollMouseButtons
=
===================
*/

void PollMouseButtons (void)
{
    int buttons = IN_MouseButtons ();

    for (int i = 0; i < 3; i++)
        if ((buttons & (1 << i)) && buttonmouse[i] != bt_nobutton)
            buttonstate[buttonmouse[i]] = true;
}



/*
===================
=
= PollJoystickButtons
=
===================
*/

void PollJoystickButtons (void)
{
    int buttons = IN_JoyButtons();

    for(int i = 0, val = 1; i < JOYBUTTONS; i++, val <<= 1)
    {
        if((buttons & val) && buttonjoy[i] != bt_nobutton)
            buttonstate[buttonjoy[i]] = true;
    }
}


// How fast a key turns the player. In the Macintosh and Super Nintendo games it is not the pace of the steps,
// on the Super Nintendo it gets faster while the button is held.
static int wholepart (double pertic)
{
    static double rest;
    const double exact = pertic * tics + rest;
    const int whole = (int) exact;

    rest = exact - whole;
    return whole;
}

static int turnpace (int pace, bool moving)
{
    static Uint32 since, last;

    if (!BURGER)
        return pace;

    const bool run = (buttonstate[bt_run] ^ always_run) != 0;
    if (MACGAME)
        return wholepart ((run ? 6 : 4) * 360 / 512.0 * 20);

    const Uint32 now = GetTimeCount ();
    if (now - last > MAXTICS + 2)
        since = now;
    last = now;
    if (moving)
        return wholepart (256 * 360 / 65536.0 * 20);
    return wholepart ((run || now - since > 32 ? 512 : now - since > 16 ? 384 : 256) * 360 / 65536.0 * 20);
}

/*
===================
=
= PollKeyboardMove
=
===================
*/

void PollKeyboardMove (void)
{
    int delta = (buttonstate[bt_run] ^ always_run) ? RUNMOVE * tics : BASEMOVE * tics; // [FG] toggle always run

    if (Keyboard[dirscan[di_north]] || SecondKey (sc_UpArrow))
        controly -= delta;
    if (Keyboard[dirscan[di_south]] || SecondKey (sc_DownArrow))
        controly += delta;
    if (Keyboard[dirscan[di_west]])
        controlx -= turnpace (delta, controly != 0);
    if (Keyboard[dirscan[di_east]])
        controlx += turnpace (delta, controly != 0);
}


/*
===================
=
= PollMouseMove
=
===================
*/

void PollMouseMove (void)
{
    static float restx, resty;
    int mousexmove, mouseymove;

    GetRelativeMouseState(&mousexmove, &mouseymove);

    // This mouse is the right touchpad, it only turns.
    if (IN_SteamDeck ())
    {
        mousexmove = IN_TouchpadMouse (mousexmove);
        mouseymove = 0;
    }

    // [FG] no sensitivity means no movement
    if (mouseadjustment)
    controlx += Smooth_Share (mousexmove * 10 / (13 - mouseadjustment), &restx);
    if (mouseadjustment_v && !port_moderncontrols)
    controly += Smooth_Share (mouseymove * 20 / (13 - mouseadjustment_v), &resty);
}


/*
===================
=
= PollJoystickMove
=
===================
*/

void PollJoystickMove (void)
{
    float movex, movey, turnx;

    IN_GetPadSticks (&movex, &movey, &turnx);

    if (port_sticks == STICKS_CLASSIC)
    {
        // Everything on the left stick like in 1992, the right one only strafes.
        const float swap = movex;
        movex = turnx;
        turnx = swap;
    }

    // The left stick walks up to half way and runs beyond it.
    controly += (int) (movey * RUNMOVE * tics);
    controlstrafe += (int) (movex * RUNMOVE * tics);

    // The right stick turns slowly near the center for aiming.
    const float curve = turnx * (0.35f + 0.65f * fabsf(turnx));
    controlx += (int) (curve * (25 + 9 * port_turnspeed) * tics * 70 / TickBase);

    // One degree has 20 steps, see ANGLESCALE.
    static float rest;
    controlx += Smooth_Share ((int) (IN_TouchpadTurn () * 20), &rest);

    int delta = (buttonstate[bt_run] ^ always_run) ? RUNMOVE * tics : BASEMOVE * tics; // [FG] toggle always run

    if (buttonstate[bt_movebackward])
        controly += delta;
    else if (buttonstate[bt_moveforward])
        controly -= delta;
    if (buttonstate[bt_turnright])
        controlx += turnpace (delta, controly != 0);
    else if (buttonstate[bt_turnleft])
        controlx -= turnpace (delta, controly != 0);
}

/*
===================
=
= PollControls
=
= Gets user or demo input, call once each frame
=
= controlx              set between -100 and 100 per tic
= controly
= buttonheld[]  the state of the buttons LAST frame
= buttonstate[] the state of the buttons THIS frame
=
===================
*/

void PollControls (void)
{
    int max, min, i;
    byte buttonbits;

    IN_ProcessEvents();

//
// get timing info for last frame
//
    if (demoplayback && SNESGAME)
    {
        // Like on the console: 1/15 of a second in the game, but the picture needed more than that
        int32_t passed;

        while ((passed = (int32_t) GetTimeCount() - lasttimecount) >= 0 && passed < SNESDEMOTICS)
        {
            Smooth_Refresh();
            SDL_Delay(1);
        }
        Smooth_Refresh();
        lasttimecount = passed < 0 || passed > 3 * SNESDEMOTICS ? (int32_t) GetTimeCount() : lasttimecount + SNESDEMOTICS;
        tics = 4;
    }
    else if (demoplayback || demorecord)   // demo recording and playback needs to be constant
    {
        // wait up to DEMOTICS Wolf tics
        uint32_t curtime = SDL_GetTicks();

        // The demos before 1.4 have the length of every step in them.
        const int demotics = RULES < 140 && demoplayback ? demoptr[3] : DEMOTICS;

        lasttimecount += demotics;
        int32_t timediff = (lasttimecount * 100) / 7 - curtime;
        if(timediff > 0)
            VL_Delay(timediff);

        if(timediff < -2 * DEMOTICS)       // more than 2-times DEMOTICS behind?
            lasttimecount = (curtime * 7) / 100;    // yes, set to current timecount

        tics = demotics;
    }
    else
        CalcTics ();

    controlx = 0;
    controly = 0;
    controlstrafe = 0;
    memcpy (buttonheld, buttonstate, sizeof (buttonstate));
    memset (buttonstate, 0, sizeof (buttonstate));

    if (demoplayback && SNESGAME)
    {
        if (!Snes_ReadDemo ())
            playstate = ex_completed;
        return;
    }

    if (demoplayback)
    {
        //
        // read commands from demo buffer
        //
        buttonbits = *demoptr++;
        for (i = 0; i < NUMBUTTONS; i++)
        {
            buttonstate[i] = buttonbits & 1;
            buttonbits >>= 1;
        }

        controlx = *demoptr++;
        controly = *demoptr++;
        if (RULES < 140)
            demoptr++;

        if (demoptr >= lastdemoptr)
            playstate = ex_completed;   // demo is done

        controlx *= (int) tics;
        controly *= (int) tics;

        return;
    }


//
// get button states
//
    PollKeyboardButtons ();

    if (mouseenabled)
        PollMouseButtons ();

    if (joystickenabled)
        PollJoystickButtons ();

//
// get movements
//
    PollKeyboardMove ();

    if (mouseenabled)
        PollMouseMove ();

    if (joystickenabled)
        PollJoystickMove ();

//
// bound movement to a maximum
//
    max = 100 * tics;
    min = -max;
    if (controlx > max)
        controlx = max;
    else if (controlx < min)
        controlx = min;

    if (controly > max)
        controly = max;
    else if (controly < min)
        controly = min;

    if (demorecord)
    {
        //
        // save info out to demo buffer
        //
        controlx /= (int) tics;
        controly /= (int) tics;

        buttonbits = 0;

        // TODO: Support 32-bit buttonbits
        for (i = NUMBUTTONS - 1; i >= 0; i--)
        {
            buttonbits <<= 1;
            if (buttonstate[i])
                buttonbits |= 1;
        }

        *demoptr++ = buttonbits;
        *demoptr++ = controlx;
        *demoptr++ = controly;

        if (demoptr >= lastdemoptr - 8)
            playstate = ex_completed;
        else
        {
            controlx *= (int) tics;
            controly *= (int) tics;
        }
    }
}



//==========================================================================



///////////////////////////////////////////////////////////////////////////
//
//      CenterWindow() - Generates a window of a given width & height in the
//              middle of the screen
//
///////////////////////////////////////////////////////////////////////////
#define MAXX    320
#define MAXY    160

void CenterWindow (word w, word h)
{
    US_DrawWindow (((MAXX / 8) - w) / 2, ((MAXY / 8) - h) / 2, w, h);
}

//===========================================================================


// Is a button for the pause held?
static boolean PauseHeld (void)
{
    const int joystick = joystickenabled ? IN_JoyButtons () : 0, mouse = mouseenabled ? IN_MouseButtons () : 0;

    for (int i = 0; i < 32; i++)
        if (joystick >> i & 1 && buttonjoy[i] == bt_pause)
            return true;
    for (size_t i = 0; i < lengthof(buttonmouse); i++)
        if (mouse >> i & 1 && buttonmouse[i] == bt_pause)
            return true;
    return Keyboard[SDLK_PAUSE] || (buttonscan[bt_pause] != sc_None && Keyboard[buttonscan[bt_pause]]);
}

// Only the button for the pause ends it
static void WaitForPause (void)
{
    boolean held = true;            // the one that started it has to be released first

    while (!PausedItself)
    {
        IN_WaitAndProcessEvents ();
        const boolean now = PauseHeld ();
        if (now && !held)
        {
            while (PauseHeld ())    // or the next pause would begin
                IN_WaitAndProcessEvents ();
            IN_ClearKeysDown ();
            return;
        }
        held = now;
    }
    IN_Ack ();
}

/*
=====================
=
= CheckKeys
=
=====================
*/

void CheckKeys (void)
{
    ScanCode scan;


    if (screenfaded || demoplayback)    // don't do anything with a faded screen
        return;

    if (MACGAME && Mac_CheckCheats () && playstate == ex_warped)
        return;

    scan = LastScan;


    if (gamelayout->spear)
    {
        //
        // SECRET CHEAT CODE: TAB-G-F10
        //
        if (Keyboard[sc_Tab] && Keyboard[sc_G] && Keyboard[sc_F10])
        {
            WindowH = 160;
            if (godmode)
            {
                Message ("God mode OFF");
                SD_PlaySound (NOBONUSSND);
            }
            else
            {
                Message ("God mode ON");
                SD_PlaySound (ENDBONUS2SND);
            }

            IN_Ack ();
            godmode ^= 1;
            DrawPlayBorderSides ();
            IN_ClearKeysDown ();
            return;
        }
    }


    //
    // SECRET CHEAT CODE: 'MLI'
    //
    if (Keyboard[sc_M] && Keyboard[sc_L] && Keyboard[sc_I] && !PROTO && !BURGER)
    {
        gamestate.health = 100;
        gamestate.ammo = 99;
        gamestate.keys = 3;
        gamestate.score = 0;
        gamestate.TimeCount += 42000L;
        GiveWeapon (wp_chaingun);
        DrawWeapon ();
        DrawHealth ();
        DrawKeys ();
        DrawAmmo ();
        DrawScore ();

        ClearMemory ();
        CA_CacheGrChunk (STARTFONT + 1);
        ClearSplitVWB ();

        Message (STR_CHEATER1 "\n"
                 STR_CHEATER2 "\n\n" STR_CHEATER3 "\n" STR_CHEATER4 "\n" STR_CHEATER5);

        UNCACHEGRCHUNK (STARTFONT + 1);
        IN_ClearKeysDown ();
        IN_Ack ();

        if (viewsize < 17)
            DrawPlayBorder ();
    }

    //
    // OPEN UP DEBUG KEYS
    //
    if (Keyboard[sc_BackSpace] && Keyboard[sc_LShift] && Keyboard[sc_Alt] && param_debugmode)
    {
        ClearMemory ();
        CA_CacheGrChunk (STARTFONT + 1);
        ClearSplitVWB ();

        Message ("Debugging keys are\nnow available!");
        UNCACHEGRCHUNK (STARTFONT + 1);
        IN_ClearKeysDown ();
        IN_Ack ();

        DrawPlayBorderSides ();
        DebugOk = 1;
    }

    //
    // TRYING THE KEEN CHEAT CODE!
    //
    if (Keyboard[sc_B] && Keyboard[sc_A] && Keyboard[sc_T] && !PROTO && !BURGER)
    {
        ClearMemory ();
        CA_CacheGrChunk (STARTFONT + 1);
        ClearSplitVWB ();

        Message ("Commander Keen is also\n"
                 "available from Apogee, but\n"
                 "then, you already know\n" "that - right, Cheatmeister?!");

        UNCACHEGRCHUNK (STARTFONT + 1);
        IN_ClearKeysDown ();
        IN_Ack ();

        if (viewsize < 18)
            DrawPlayBorder ();
    }

//
// pause key weirdness can't be checked as a scan code
//
    if(buttonstate[bt_pause]) Paused = true;
    if(Paused)
    {
        IN_UpdateGrab();
        int lastoffs = 0;
        // The Macintosh holds the sounds too, the others play them to the end
        if (MACGAME)
            SD_Hold (true, !port_pausemusic);
        if (port_pausemusic)
            SD_SetMusicFade (PAUSEMUSIC);
        else if (!MACGAME)
            lastoffs = StopMusic();
        if (BURGER)
            Burger_DrawPaused ();
        else
            LatchDrawPic (20 - 4, 80 - 2 * 8, PAUSEDPIC);
        VH_UpdateScreen();
        WaitForPause ();
        Paused = PausedItself = false;
        if (MACGAME)
            SD_Hold (false, false);
        if (port_pausemusic)
            SD_SetMusicFade (100);
        else if (!MACGAME)
            ContinueMusic(lastoffs);
        lasttimecount = GetTimeCount();
        return;
    }

    Map_CheckCode ();
    if (Pad_CheckKeys ())
        return;
    if (playstate == ex_warped)
        return;

    if (ROTT && !Keyboard[sc_Tab])
        Rott_CheckKeys ();

    if (Map_KeyPressed ())
    {
        Map_Show ();
        return;
    }

//
// F1-F7/ESC to enter control panel
//
    if (
           scan == sc_F10 ||
           scan == sc_F9 || scan == sc_F7 || scan == sc_F8)     // pop up quit dialog
    {
        ClearMemory ();
        ClearSplitVWB ();
        US_ControlPanel (scan);
        Pad_Release ();

        DrawPlayBorderSides ();

        SETFONTCOLOR (0, 15);
        IN_ClearKeysDown ();
        return;
    }

    if ((scan >= sc_F1 && scan <= sc_F9) || scan == sc_Escape || buttonstate[bt_esc])
    {
        int lastoffs = StopMusic ();
        ClearMemory ();
        VW_FadeOut ();

        US_ControlPanel (buttonstate[bt_esc] ? sc_Escape : scan);
        Pad_Release ();

        SETFONTCOLOR (0, 15);
        IN_ClearKeysDown ();
        VW_FadeOut();
        if(viewsize != 21)
            DrawPlayScreen ();
        if (!startgame && !loadedgame)
            ContinueMusic (lastoffs);
        if (loadedgame)
            playstate = ex_abort;
        lasttimecount = GetTimeCount();
        return;
    }

//
// TAB-? debug keys
//
    if (Keyboard[sc_Tab] && DebugOk)
    {
        CA_CacheGrChunk (STARTFONT);
        fontnumber = 0;
        SETFONTCOLOR (0, 15);
        if (DebugKeys () && viewsize < 20)
            DrawPlayBorder ();       // dont let the blue borders flash

        lasttimecount = GetTimeCount();
        return;
    }
}


//===========================================================================

/*
#############################################################################

                                  The objlist data structure

#############################################################################

objlist containt structures for every actor currently playing.  The structure
is accessed as a linked list starting at *player, ending when ob->next ==
NULL.  GetNewObj inserts a new object at the end of the list, meaning that
if an actor spawn another actor, the new one WILL get to think and react the
same frame.  RemoveObj unlinks the given object and returns it to the free
list, but does not damage the objects ->next pointer, so if the current object
removes itself, a linked list following loop can still safely get to the
next element.

<backwardly linked free list>

#############################################################################
*/


/*
=========================
=
= InitActorList
=
= Call to clear out the actor object lists returning them all to the free
= list.  Allocates a special spot for the player.
=
=========================
*/

int objcount;

void InitActorList (void)
{
    int i;
    const int count = BURGER ? MAXACTORS : 150;     // like in the original

//
// init the actor lists
//
    for (i = 0; i < count; i++)
    {
        objlist[i].prev = &objlist[i + 1];
        objlist[i].next = NULL;
    }

    objlist[count - 1].prev = NULL;

    objfreelist = &objlist[0];
    lastobj = NULL;

    objcount = 0;

//
// give the player the first free spots
//
    GetNewActor ();
    player = newobj;

}

//===========================================================================

/*
=========================
=
= GetNewActor
=
= Sets the global variable new to point to a free spot in objlist.
= The free spot is inserted at the end of the liked list
=
= When the object list is full, the caller can either have it bomb out ot
= return a dummy object pointer that will never get used
=
=========================
*/

void GetNewActor (void)
{
    if (!objfreelist)
        Quit ("GetNewActor: No free spots in objlist!");

    newobj = objfreelist;
    objfreelist = newobj->prev;
    memset (newobj, 0, sizeof (*newobj));

    if (lastobj)
        lastobj->next = newobj;
    newobj->prev = lastobj;     // new->next is allready NULL from memset

    newobj->active = ac_no;
    lastobj = newobj;

    objcount++;
}

//===========================================================================

/*
=========================
=
= RemoveObj
=
= Add the given object back into the free list, and unlink it from it's
= neighbors
=
=========================
*/

void RemoveObj (objtype * gone)
{
    if (gone == player)
        Quit ("RemoveObj: Tried to remove the player!");

    gone->state = NULL;

//
// fix the next object's back link
//
    if (gone == lastobj)
        lastobj = (objtype *) gone->prev;
    else
        gone->next->prev = gone->prev;

//
// fix the previous object's forward link
//
    gone->prev->next = gone->next;

//
// add it back in to the free list
//
    gone->prev = objfreelist;
    objfreelist = gone;

    objcount--;
}

/*
=============================================================================

                                                MUSIC STUFF

=============================================================================
*/


/*
=================
=
= StopMusic
=
=================
*/
int StopMusic (void)
{
    int lastoffs = SD_MusicOff ();

    UNCACHEAUDIOCHUNK (STARTMUSIC + lastmusicchunk);

    return lastoffs;
}

//==========================================================================


static musicnames levelsong (void)
{
    return BURGER ? (musicnames) 0 : (musicnames) (PROTO ? Proto_Song () : songs[gamestate.mapon + gamestate.episode % 6 * 10]);
}

/*
=================
=
= StartMusic
=
=================
*/

void StartMusic ()
{
    SD_MusicOff ();
    lastmusicchunk = levelsong ();
    SD_StartMusic(BURGER ? BURGERSONG + Burger_Song () : STARTMUSIC + lastmusicchunk);
}

void ContinueMusic (int offs)
{
    SD_MusicOff ();
    lastmusicchunk = levelsong ();
    SD_ContinueMusic(BURGER ? BURGERSONG + Burger_Song () : STARTMUSIC + lastmusicchunk, offs);
}

/*
=============================================================================

                                        PALETTE SHIFTING STUFF

=============================================================================
*/

#define NUMREDSHIFTS    6
#define REDSTEPS        8

#define NUMWHITESHIFTS  3
#define WHITESTEPS      20
#define WHITETICS       6


SDL_Color redshifts[NUMREDSHIFTS][256];
SDL_Color whiteshifts[NUMWHITESHIFTS][256];

int damagecount, bonuscount;
boolean palshifted;

/*
=====================
=
= InitRedShifts
=
=====================
*/

void InitRedShifts (void)
{
    SDL_Color *workptr, *baseptr;
    int i, j, delta;


//
// fade through intermediate frames
//
    for (i = 1; i <= NUMREDSHIFTS; i++)
    {
        workptr = redshifts[i - 1];
        baseptr = gamepal;

        for (j = 0; j <= 255; j++)
        {
            delta = 256 - baseptr->r;
            workptr->r = baseptr->r + delta * i / REDSTEPS;
            delta = -baseptr->g;
            workptr->g = baseptr->g + delta * i / REDSTEPS;
            delta = -baseptr->b;
            workptr->b = baseptr->b + delta * i / REDSTEPS;
            baseptr++;
            workptr++;
        }
    }

    for (i = 1; i <= NUMWHITESHIFTS; i++)
    {
        workptr = whiteshifts[i - 1];
        baseptr = gamepal;

        for (j = 0; j <= 255; j++)
        {
            delta = 256 - baseptr->r;
            workptr->r = baseptr->r + delta * i / WHITESTEPS;
            delta = 248 - baseptr->g;
            workptr->g = baseptr->g + delta * i / WHITESTEPS;
            delta = 0-baseptr->b;
            workptr->b = baseptr->b + delta * i / WHITESTEPS;
            baseptr++;
            workptr++;
        }
    }
}


/*
=====================
=
= ClearPaletteShifts
=
=====================
*/

void ClearPaletteShifts (void)
{
    bonuscount = damagecount = 0;
    palshifted = false;
}


/*
=====================
=
= StartBonusFlash
=
=====================
*/

void StartBonusFlash (void)
{
    if (MACGAME && !port_macflashes)
        return;                                 // the screen did not flash on the Macintosh
    bonuscount = SNESGAME ? 16 : NUMWHITESHIFTS * WHITETICS;    // white shift palette
}


/*
=====================
=
= StartDamageFlash
=
=====================
*/

void StartDamageFlash (int damage)
{
    if (MACGAME && !port_macflashes)
        return;
    damagecount += damage;
    if (SNESGAME)
        damagecount = SDL_min (damagecount, 100);
}


/*
=====================
=
= UpdatePaletteShifts
=
=====================
*/

// The Super Nintendo adds red or gold to the colors, in 32 steps. The counts are in 1/15 of a second.
static int snesred;

int Snes_Red (void)
{
    return snesred;
}

void Snes_Tint (double gold, double red)
{
    SDL_Color colors[256];

    snesred = (int) (red * 2);
    if (gold > red)
        red = gold;
    else
        gold = 0;
    for (int i = 0; i < 256; i++)
    {
        colors[i] = gamepal[i];
        colors[i].r = (Uint8) SDL_min (gamepal[i].r + (int) (red * 255 / 31), 255);
        colors[i].g = (Uint8) SDL_min (gamepal[i].g + (int) (gold * 255 / 31), 255);
    }
    VL_SetPalette (colors, false);
    palshifted = true;
}

static void updatesnestint (void)
{
    static double rest;

    // Smooth motion: the color fades evenly instead of in steps, and one half faster
    for (rest += port_smooth ? tics * 1.5 : tics; rest >= 4; rest -= 4)
    {
        bonuscount = SDL_max (bonuscount - 1, 0);
        damagecount = SDL_max (damagecount - 1, 0);
    }
    double red = damagecount >> 1, gold = bonuscount >> 1;
    if (port_smooth)
    {
        red = SDL_max ((damagecount - rest / 4) / 2, 0.0);
        gold = SDL_max ((bonuscount - rest / 4) / 2, 0.0);
    }
    red = godmode ? 0 : SDL_min (red, 31.0);
    if (red > 0 || gold > 0)
        Snes_Tint (gold, red);
    else if (palshifted)
    {
        VL_SetPalette (gamepal, false);
        palshifted = false;
        snesred = 0;
    }
}

void UpdatePaletteShifts (void)
{
    int red, white;

    if (SNESGAME)
    {
        updatesnestint ();
        return;
    }

    if (bonuscount)
    {
        white = bonuscount / WHITETICS + 1;
        if (white > NUMWHITESHIFTS)
            white = NUMWHITESHIFTS;
        bonuscount -= tics;
        if (bonuscount < 0)
            bonuscount = 0;
    }
    else
        white = 0;


    if (damagecount)
    {
        red = damagecount / 10 + 1;
        if (red > NUMREDSHIFTS)
            red = NUMREDSHIFTS;

        damagecount -= tics;
        if (damagecount < 0)
            damagecount = 0;
    }
    else
        red = 0;

    if (red)
    {
        VL_SetPalette (redshifts[red - 1], false);
        palshifted = true;
    }
    else if (white)
    {
        VL_SetPalette (whiteshifts[white - 1], false);
        palshifted = true;
    }
    else if (palshifted)
    {
        VL_SetPalette (gamepal, false);        // back to normal
        palshifted = false;
    }
}


/*
=====================
=
= FinishPaletteShifts
=
= Resets palette to normal if needed
=
=====================
*/

void FinishPaletteShifts (void)
{
    if (palshifted)
    {
        palshifted = 0;
        VL_SetPalette (gamepal, true);
    }
}


/*
=============================================================================

                                                CORE PLAYLOOP

=============================================================================
*/


/*
=====================
=
= DoActor
=
=====================
*/

void DoActor (objtype * ob)
{
    void (*think) (objtype *);

    if (!ob->active && !AreaByPlayer (ob->areanumber))
        return;

    if (!(ob->flags & (FL_NONMARK | FL_NEVERMARK)))
        actorat[ob->tilex][ob->tiley] = NULL;

//
// non transitional object
//

    if (!ob->ticcount)
    {
        think = (void (*)(objtype *)) ob->state->think;
        if (think)
        {
            think (ob);
            if (!ob->state)
            {
                RemoveObj (ob);
                return;
            }
        }

        if (ob->flags & FL_NEVERMARK)
            return;

        if ((ob->flags & FL_NONMARK) && actorat[ob->tilex][ob->tiley])
            return;

        actorat[ob->tilex][ob->tiley] = ob;
        return;
    }

//
// transitional object
//
    ob->ticcount -= (short) tics;
    while (ob->ticcount <= 0)
    {
        think = (void (*)(objtype *)) ob->state->action;        // end of state action
        if (think)
        {
            think (ob);
            if (!ob->state)
            {
                RemoveObj (ob);
                return;
            }
        }

        ob->state = &states[ob->state->next];

        if (!ob->state)
        {
            RemoveObj (ob);
            return;
        }

        if (!ob->state->tictime)
        {
            ob->ticcount = 0;
            goto think;
        }

        ob->ticcount += ob->state->tictime;
    }

think:
    //
    // think
    //
    think = (void (*)(objtype *)) ob->state->think;
    if (think)
    {
        think (ob);
        if (!ob->state)
        {
            RemoveObj (ob);
            return;
        }
    }

    if (ob->flags & FL_NEVERMARK)
        return;

    if ((ob->flags & FL_NONMARK) && actorat[ob->tilex][ob->tiley])
        return;

    actorat[ob->tilex][ob->tiley] = ob;
}

//==========================================================================


/*
===================
=
= PlayLoop
=
===================
*/
int32_t funnyticount;


void PlayLoop (void)
{


    playstate = ex_stillplaying;
    lasttimecount = GetTimeCount();
    frameon = 0;
    anglefrac = 0;
    facecount = 0;
    funnyticount = 0;
    memset (buttonstate, 0, sizeof (buttonstate));
    ClearPaletteShifts ();

    if (demoplayback)
        IN_StartAck ();
    Smooth_Reset ();

    do
    {
        Smooth_WaitForTic ();
        PollControls ();
        Smooth_BeginStep ();

//
// actor thinking
//
        madenoise = false;

        MoveDoors ();
        MovePWalls ();

        for (obj = player; obj; obj = obj->next)
            DoActor (obj);
        if (SNESGAME)
        {
            Burger_UpdateFace ();
            Snes_FindTargets ();
        }

        UpdatePaletteShifts ();

        Smooth_EndStep ();
        Smooth_Refresh ();

        //
        // MAKE FUNNY FACE IF BJ DOESN'T MOVE FOR AWHILE
        //
        if (HASPIC (BJWAITING1PIC))
        {
            funnyticount += tics;
            if (funnyticount > 30l * 70)
            {
                funnyticount = 0;
                if(viewsize != 21)
                    StatusDrawFace(BJWAITING1PIC + (US_RndT () & 1));
                facecount = 0;
            }
        }

        gamestate.TimeCount += tics;

        UpdateSoundLoc ();      // JAB
        if (screenfaded)
            VW_FadeIn ();

        CheckKeys ();
        IN_UpdateGrab();

//
// debug aids
//
        if (singlestep)
        {
            VW_WaitVBL (singlestep);
            lasttimecount = GetTimeCount();
        }
        if (extravbls)
            VW_WaitVBL (extravbls);

        if (demoplayback)
        {
            if (IN_CheckAck ())
            {
                IN_ClearKeysDown ();
                playstate = ex_abort;
            }
        }
    }
    while (!playstate && !startgame);

    if (playstate != ex_died)
        FinishPaletteShifts ();
}
