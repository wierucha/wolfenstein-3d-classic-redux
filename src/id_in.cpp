//
//	ID Engine
//	ID_IN.c - Input Manager
//	v1.0d1
//	By Jason Blochowiak
//

//
//	This module handles dealing with the various input devices
//
//	Depends on: Memory Mgr (for demo recording), Sound Mgr (for timing stuff),
//				User Mgr (for command line parms)
//
//	Globals:
//		LastScan - The keyboard scan code of the last key pressed
//		LastASCII - The ASCII value of the last key pressed
//	DEBUG - there are more globals
//

#include "wl_def.h"
#include "port.h"
#include <math.h>


/*
=============================================================================

					GLOBAL VARIABLES

=============================================================================
*/


//
// configuration variables
//
boolean MousePresent;
boolean grabmouse = true;

// There's no SDLK_LAST anymore. If your program had a lookup table of
// SDLK_LAST elements, to map between SDL keys and whatever your
// application wanted internally, that's no longer feasible. Use a hash
// table instead. A std::map will do.
// <https://wiki.libsdl.org/MigrationGuide>

// 	Global variables
std::unordered_map<ScanCode, boolean> Keyboard;
volatile boolean	Paused;
volatile boolean	PausedItself;		// not by the player, then every button goes on
volatile char		LastASCII;

// Letters that were typed one after the other, for the Macintosh cheats
static char typed[32];
static unsigned typedin, typedout;
ScanCode	LastScan;

//KeyboardDef	KbdDefs = {0x1d,0x38,0x47,0x48,0x49,0x4b,0x4d,0x4f,0x50,0x51};
static KeyboardDef KbdDefs = {
    sc_Control,             // button0
    sc_Alt,                 // button1
    sc_Home,                // upleft
    sc_UpArrow,             // up
    sc_PgUp,                // upright
    sc_LeftArrow,           // left
    sc_RightArrow,          // right
    sc_End,                 // downleft
    sc_DownArrow,           // down
    sc_PgDn                 // downright
};

static SDL_Gamepad *Gamepad;
static boolean padused;

/*
=============================================================================

					LOCAL VARIABLES

=============================================================================
*/
byte        ASCIINames[] =		// Unshifted ASCII for scan codes       // TODO: keypad
{
//	 0   1   2   3   4   5   6   7   8   9   A   B   C   D   E   F
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,8  ,9  ,0  ,0  ,0  ,13 ,0  ,0  ,	// 0
    0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,27 ,0  ,0  ,0  ,	// 1
	' ',0  ,0  ,0  ,0  ,0  ,0  ,39 ,0  ,0  ,'*','+',',','-','.','/',	// 2
	'0','1','2','3','4','5','6','7','8','9',0  ,';',0  ,'=',0  ,0  ,	// 3
	'`','a','b','c','d','e','f','g','h','i','j','k','l','m','n','o',	// 4
	'p','q','r','s','t','u','v','w','x','y','z','[',92 ,']',0  ,0  ,	// 5
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,	// 6
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0		// 7
};
byte ShiftNames[] =		// Shifted ASCII for scan codes
{
//	 0   1   2   3   4   5   6   7   8   9   A   B   C   D   E   F
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,8  ,9  ,0  ,0  ,0  ,13 ,0  ,0  ,	// 0
    0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,27 ,0  ,0  ,0  ,	// 1
	' ',0  ,0  ,0  ,0  ,0  ,0  ,34 ,0  ,0  ,'*','+','<','_','>','?',	// 2
	')','!','@','#','$','%','^','&','*','(',0  ,':',0  ,'+',0  ,0  ,	// 3
	'~','A','B','C','D','E','F','G','H','I','J','K','L','M','N','O',	// 4
	'P','Q','R','S','T','U','V','W','X','Y','Z','{','|','}',0  ,0  ,	// 5
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,	// 6
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0		// 7
};
static	boolean		IN_Started;

static	Direction	DirTable[] =		// Quick lookup for total direction
{
    dir_NorthWest,	dir_North,	dir_NorthEast,
    dir_West,		dir_None,	dir_East,
    dir_SouthWest,	dir_South,	dir_SouthEast
};


///////////////////////////////////////////////////////////////////////////
//
//	INL_GetMouseButtons() - Gets the status of the mouse buttons from the
//		mouse driver
//
///////////////////////////////////////////////////////////////////////////

static boolean screenvisible;
static boolean window_focused;
static int window_w, window_h;

static boolean MouseShouldBeGrabbed(void)
{
   // if the window doesnt have focus, never grab it

   if (!window_focused)
      return false;

   // The touchscreen of the Steam Deck needs the place of the mouse.
   if (IN_TouchMenus())
      return false;

   // always grab the mouse when full screen (dont want to
   // see the mouse pointer)

   if (fullscreen)
      return true;

   // if we specify not to grab the mouse, never grab

   if (!grabmouse)
      return false;

   // when menu is active or game is paused, release the mouse

   if (Paused || menuactive)
      return false;

   // only grab mouse when playing levels (but not demos)

   return ingame && !demoplayback;
}

static void SetShowCursor(boolean show)
{
   // When the cursor is hidden, grab the input.
   // Relative mode implicitly hides the cursor.

   SDL_SetWindowRelativeMouseMode(window, !show);
   SDL_GetRelativeMouseState(NULL, NULL);
}

void IN_UpdateGrab(void)
{
   static boolean currently_grabbed = false;
   boolean grab;

   grab = MouseShouldBeGrabbed();

   if (grab && !currently_grabbed)
   {
      SetShowCursor(false);
   }

   if (!grab && currently_grabbed)
   {
      int screen_w, screen_h;

      SetShowCursor(true);
      if (IN_SteamDeck())
         SDL_HideCursor();

      // When releasing the mouse from grab, warp the mouse cursor to
      // the bottom-right of the screen. This is a minimally distracting
      // place for it to appear - we may only have released the grab
      // because we're at an end of level intermission screen, for
      // example.

      SDL_GetWindowSize(window, &screen_w, &screen_h);
      SDL_WarpMouseInWindow(window, screen_w - 16, screen_h - 16);
      SDL_GetRelativeMouseState(NULL, NULL);
   }

   currently_grabbed = grab;
}

// Returns the whole-pixel mouse motion since the last call and carries the fraction over.
Uint32 GetRelativeMouseState(int *x, int *y)
{
    static float xrest, yrest;
    float fx, fy;

    const Uint32 buttons = SDL_GetRelativeMouseState(&fx, &fy);
    fx += xrest;
    fy += yrest;

    const int ix = (int)fx;
    const int iy = (int)fy;
    xrest = fx - ix;
    yrest = fy - iy;

    if (x) *x = ix;
    if (y) *y = iy;

    return IN_FingerDown() ? buttons & ~SDL_BUTTON_LMASK : buttons;
}

static unsigned int mouse_button_state = 0;

static void UpdateMouseButtonState(unsigned int button, boolean on)
{
    // Note: button "0" is left, button "1" is right,
    // button "2" is middle for Doom.  This is different
    // to how SDL sees things.

    switch (button)
    {
        case SDL_BUTTON_LEFT:
            button = 0;
            break;

        case SDL_BUTTON_RIGHT:
            button = 1;
            break;

        case SDL_BUTTON_MIDDLE:
            button = 2;
            break;

        default:
            return;
    }

    // Turn bit representing this button on or off.

    if (on)
    {
        mouse_button_state |= (1 << button);
    }
    else
    {
        mouse_button_state &= ~(1 << button);
    }
}

static void I_HandleMouseEvent(SDL_Event *sdlevent)
{
    switch (sdlevent->type)
    {
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            UpdateMouseButtonState(sdlevent->button.button, true);
            break;

        case SDL_EVENT_MOUSE_BUTTON_UP:
            UpdateMouseButtonState(sdlevent->button.button, false);
            break;

        default:
            break;
    }
}

static int
INL_GetMouseButtons(void)
{
    return mouse_button_state;
}

///////////////////////////////////////////////////////////////////////////
//
//	Gamepad support
//
//	The pad is reported as 16 buttons, the triggers count as buttons:
//	A B X Y LB RB LT RT Back Start LS RS Up Right Down Left
//	which are Cross Circle Square Triangle L1 R1 L2 R2 Create Options L3 R3 on PlayStation pads.
//
///////////////////////////////////////////////////////////////////////////
static const SDL_GamepadButton PadButtons[JOYBUTTONS] =
{
    SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST,
    SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
    SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
    SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID,
    SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START,
    SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
    SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
    SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT
};

static SDL_JoystickID firstpad;

// All pads are open, a button on another one switches to it. With --joystick only the chosen one is open.
static void OpenPad(SDL_JoystickID id)
{
    if(param_joystickindex < 0 || (param_joystickindex > 0 && Gamepad) || SDL_GetGamepadFromID(id))
        return;

    SDL_Gamepad *const pad = SDL_OpenGamepad(id);
    if(!pad)
        return;
    printf("Controller: %s\n", SDL_GetGamepadName(pad));
    if(!firstpad)
        firstpad = id;
    if(!Gamepad)
    {
        Gamepad = pad;
        padused = true;
    }
}

static void OpenFirstPad(int first)
{
    int count = 0;
    SDL_JoystickID *const pads = SDL_GetGamepads(&count);

    for(int i = first; pads && i < count; i++)
        OpenPad(pads[i]);
    SDL_free(pads);
}

// Steam sets this for all games on a Steam Deck, Proton passes it on.
boolean IN_SteamDeck(void)
{
    static const char *const deck = SDL_getenv("SteamDeck");

    return deck != NULL && !strcmp(deck, "1");
}

// The controls of the Steam Deck look like an Xbox 360 pad.
static bool IsDeckPad(void)
{
    if(!IN_SteamDeck())
        return false;
    if(!Gamepad)
        return true;

    // Steam knows what a pad really is, but does not tell it to every game.
    if(SDL_GetGamepadSteamHandle(Gamepad))
    {
        const Uint16 vendor = SDL_GetGamepadVendorForID(SDL_GetGamepadID(Gamepad));
        return vendor == 0x28de || vendor == 0;         // Valve
    }

    // The own controls are always there, so they are the first ones.
    return SDL_GetGamepadID(Gamepad) == firstpad;
}

// The buttons are at the same places on all pads, only their names differ.
int IN_PadStyle(void)
{
    // Steam Input shows every pad as an Xbox pad, the real type is still known.
    const SDL_GamepadType type = Gamepad ? SDL_GetRealGamepadTypeForID(SDL_GetGamepadID(Gamepad))
                                         : SDL_GAMEPAD_TYPE_UNKNOWN;

    if(port_padicons == PADICONS_XBOX)
        return PADSTYLE_XBOX;
    if(port_padicons == PADICONS_DECK)
        return PADSTYLE_DECK;
    if(port_padicons == PADICONS_PS && type != SDL_GAMEPAD_TYPE_PS3 && type != SDL_GAMEPAD_TYPE_PS4)
        return PADSTYLE_PS5;

    switch(type)
    {
        case SDL_GAMEPAD_TYPE_PS3: return PADSTYLE_PS3;
        case SDL_GAMEPAD_TYPE_PS4: return PADSTYLE_PS4;
        case SDL_GAMEPAD_TYPE_PS5: return PADSTYLE_PS5;
        case SDL_GAMEPAD_TYPE_XBOXONE: return PADSTYLE_XBOX;
        default: return IsDeckPad() ? PADSTYLE_DECK : PADSTYLE_XBOX;
    }
}

boolean IN_PadActive(void)
{
    return Gamepad && padused && joystickenabled;
}

static void PauseGame(void)
{
    if(ingame && !demoplayback && !menuactive)
        Paused = PausedItself = true;
}

// Pauses if the computer was asleep. The clock goes on then, but nothing else does.
static void CheckSleep(void)
{
    static SDL_Time last;
    SDL_Time now;

    if(!SDL_GetCurrentTime(&now))
        return;
    if(last && now - last > SDL_NS_PER_SECOND * 5)
        PauseGame();
    last = now;
}

// Keys for Windows and not for the game, for example Win+Shift+S for a screenshot
static bool SystemKey(const SDL_KeyboardEvent *key)
{
    if(key->mod & SDL_KMOD_GUI)
        return true;

    switch(key->key)
    {
        case SDLK_LGUI:
        case SDLK_RGUI:
        case SDLK_PRINTSCREEN:
        case SDLK_VOLUMEUP:
        case SDLK_VOLUMEDOWN:
        case SDLK_MUTE:
        case SDLK_MEDIA_PLAY:
        case SDLK_MEDIA_PAUSE:
        case SDLK_MEDIA_PLAY_PAUSE:
        case SDLK_MEDIA_STOP:
        case SDLK_MEDIA_NEXT_TRACK:
        case SDLK_MEDIA_PREVIOUS_TRACK:
            return true;
        default:
            return false;
    }
}

// Handles pads that are plugged in, switched on or lost while the game runs.
void IN_HandlePadDevice(const SDL_Event *event)
{
    // The prompts follow the device that is in use.
    if(event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
       (event->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && abs(event->gaxis.value) > 16000))
    {
        // Both events have the pad at the same place.
        SDL_Gamepad *const pad = SDL_GetGamepadFromID(event->gdevice.which);

        // Sticks do not switch, a worn one on a pad that lies around would take over all the time. A button that
        // is down on both does not either, some drivers show the same pad twice.
        if(pad && pad != Gamepad && event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
           !SDL_GetGamepadButton(Gamepad, (SDL_GamepadButton)event->gbutton.button))
            Gamepad = pad;
        if(pad && pad == Gamepad)
            padused = true;
    }
    else if((event->type == SDL_EVENT_KEY_DOWN && !SystemKey(&event->key)) || (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && !IN_SteamDeck()))
    {
        // A click on the Steam Deck comes from its touchpad.
        padused = false;
    }

    if(event->type == SDL_EVENT_GAMEPAD_ADDED)
    {
        OpenPad(event->gdevice.which);
    }
    else if(event->type == SDL_EVENT_GAMEPAD_REMOVED)
    {
        SDL_Gamepad *const pad = SDL_GetGamepadFromID(event->gdevice.which);
        const bool active = pad && pad == Gamepad;

        if(pad)
            SDL_CloseGamepad(pad);
        if(active)
            Gamepad = NULL;

        // Another one that is still there takes its place.
        SDL_JoystickID *const pads = SDL_GetGamepads(NULL);
        SDL_JoystickID left = 0;
        for(int i = 0; pads && pads[i] && !left; i++)
            if(pads[i] != event->gdevice.which && SDL_GetGamepadFromID(pads[i]))
                left = pads[i];
        SDL_free(pads);
        if(active && left)
            Gamepad = SDL_GetGamepadFromID(left);
        if(event->gdevice.which == firstpad)
            firstpad = left;

        // Pause if the batteries die in the middle of a fight, but not for a pad that is not in use.
        if(active && padused && joystickenabled)
            PauseGame();
    }
}

// Reads a stick with a round dead zone, the result ranges from -1 to 1.
static void ReadStick(SDL_GamepadAxis xaxis, SDL_GamepadAxis yaxis, float *x, float *y)
{
    *x = *y = 0;
    if(!Gamepad)
        return;

    const float rawx = SDL_GetGamepadAxis(Gamepad, xaxis) / 32767.0f;
    const float rawy = SDL_GetGamepadAxis(Gamepad, yaxis) / 32767.0f;
    const float dead = port_deadzone / 100.0f;
    const float length = sqrtf(rawx * rawx + rawy * rawy);

    if(length <= dead)
        return;

    // Full deflection is reached slightly before the edge, worn sticks do not get there.
    float strength = (length - dead) / (0.95f - dead);
    if(strength > 1)
        strength = 1;
    *x = rawx / length * strength;
    *y = rawy / length * strength;
}

void IN_GetPadSticks(float *movex, float *movey, float *turnx)
{
    float turny;

    SDL_UpdateGamepads();
    if(port_sticks == STICKS_SWAPPED)
    {
        ReadStick(SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY, movex, movey);
        ReadStick(SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, turnx, &turny);
    }
    else
    {
        ReadStick(SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, movex, movey);
        ReadStick(SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY, turnx, &turny);
    }
}

// The position of a stick without dead zone, for the stick test. The range is -1 to 1.
void IN_GetRawStick(int right, float *x, float *y)
{
    *x = *y = 0;
    if(!Gamepad)
        return;

    SDL_UpdateGamepads();
    *x = SDL_GetGamepadAxis(Gamepad, right ? SDL_GAMEPAD_AXIS_RIGHTX : SDL_GAMEPAD_AXIS_LEFTX) / 32768.0f;
    *y = SDL_GetGamepadAxis(Gamepad, right ? SDL_GAMEPAD_AXIS_RIGHTY : SDL_GAMEPAD_AXIS_LEFTY) / 32768.0f;
}

boolean IN_StickMenus = true;

// Strengths range from 0 to 100.
void IN_Rumble(int low, int high, int milliseconds)
{
    if(!Gamepad || !joystickenabled || !port_rumble || demoplayback)
        return;

    if(low > 100) low = 100;
    if(high > 100) high = 100;

    // A shot must not cut off the stronger vibration of a hit.
    static Uint64 strongend;
    static int strength;
    const Uint64 now = SDL_GetTicks();
    if(now < strongend && low + high < strength)
        return;
    strongend = now + milliseconds;
    strength = low + high;

    SDL_RumbleGamepad(Gamepad, (Uint16)(low * port_rumble * 65535 / 10000), (Uint16)(high * port_rumble * 65535 / 10000),
                      milliseconds);
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_GetJoyDelta() - Returns the direction of the left stick and the
//		directional pad for the menus (from +/-127)
//
///////////////////////////////////////////////////////////////////////////
void IN_GetJoyDelta(int *dx,int *dy)
{
    *dx = *dy = 0;
    if(!Gamepad)
        return;

    float x, y;
    SDL_UpdateGamepads();
    ReadStick(SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, &x, &y);
    if(!IN_StickMenus)
        x = y = 0;

    // Only the main direction counts, a sloppy diagonal must not change it.
    if(fabsf(x) > fabsf(y))
        *dx = (int)(x * 127);
    else
        *dy = (int)(y * 127);

    if(SDL_GetGamepadButton(Gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP))
        *dx = 0, *dy = -127;
    else if(SDL_GetGamepadButton(Gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN))
        *dx = 0, *dy = 127;
    else if(SDL_GetGamepadButton(Gamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT))
        *dx = -127, *dy = 0;
    else if(SDL_GetGamepadButton(Gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT))
        *dx = 127, *dy = 0;
}

/*
===================
=
= IN_JoyButtons
=
===================
*/

int IN_JoyButtons()
{
    if(!Gamepad) return 0;

    SDL_UpdateGamepads();

    int res = 0;
    for(int i = 0; i < JOYBUTTONS; i++)
        if(PadButtons[i] != SDL_GAMEPAD_BUTTON_INVALID && SDL_GetGamepadButton(Gamepad, PadButtons[i]))
            res |= 1 << i;

    if(SDL_GetGamepadAxis(Gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 8000)
        res |= 1 << 6;
    if(SDL_GetGamepadAxis(Gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 8000)
        res |= 1 << 7;

    // The touchpad of PlayStation pads is easier to hit than the small button next to it.
    if(SDL_GetGamepadButton(Gamepad, SDL_GAMEPAD_BUTTON_TOUCHPAD))
        res |= 1 << 8;
    return res;
}

boolean IN_JoyPresent()
{
    return Gamepad != NULL;
}

boolean IN_IsActivePad(SDL_JoystickID id)
{
    return Gamepad && SDL_GetGamepadID(Gamepad) == id;
}

int IN_Touchpads(void)
{
    return Gamepad ? SDL_GetNumGamepadTouchpads(Gamepad) : 0;
}

static void HandleWindowEvent(const SDL_Event *event)
{
    switch (event->type)
    {
        case SDL_EVENT_WINDOW_RESIZED:
            if (!fullscreen)
            {
                SDL_GetWindowSize(window, &window_w, &window_h);
            }
            break;

        // Don't render the screen when the window is minimized:

        case SDL_EVENT_WINDOW_MINIMIZED:
            screenvisible = false;
            break;

        case SDL_EVENT_WINDOW_MAXIMIZED:
        case SDL_EVENT_WINDOW_RESTORED:
            screenvisible = true;
            break;

        // Update the value of window_focused when we get a focus event
        //
        // We try to make ourselves be well-behaved: the grab on the mouse
        // is removed if we lose focus (such as a popup window appearing),
        // and we dont move the mouse around if we aren't focused either.

        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            window_focused = true;
            break;

        case SDL_EVENT_WINDOW_FOCUS_LOST:
            window_focused = false;
            // The Steam menu of the Steam Deck covers the game.
            if (IN_SteamDeck())
                PauseGame();
            break;

        default:
            break;
    }

    IN_UpdateGrab();
}

static boolean ToggleFullScreenKeyShortcut(const SDL_KeyboardEvent *key)
{
    Uint16 flags = (SDL_KMOD_LALT | SDL_KMOD_RALT);
#if defined(SDL_PLATFORM_MACOS)
    flags |= (SDL_KMOD_LGUI | SDL_KMOD_RGUI);
#endif
    return (key->scancode == SDL_SCANCODE_RETURN ||
            key->scancode == SDL_SCANCODE_KP_ENTER) && (key->mod & flags) != 0;
}

void IN_ApplyPadBackground(void)
{
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, port_padbackground ? "1" : "0");
}

void IN_ToggleFullScreen(void)
{
    fullscreen = !fullscreen;

    if (fullscreen)
    {
        SDL_GetWindowSize(window, &window_w, &window_h);
    }

    SDL_SetWindowFullscreen(window, fullscreen);

    if (!fullscreen)
    {
        const SDL_DisplayID display = SDL_GetDisplayForWindow(window);

        // Leaving fullscreen is asynchronous on some platforms.
        SDL_SyncWindow(window);

        if (!window_w || !window_h)
        {
            VL_GetWindowedSize(&window_w, &window_h);
        }
        SDL_SetWindowSize(window, window_w, window_h);
        SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED_DISPLAY(display), SDL_WINDOWPOS_CENTERED_DISPLAY(display));
    }
}

// [FG] map mouse wheel to key presses
static unsigned int mwheelsym = 0;
static inline void mwheelkey (int type)
{
    SDL_Event event;

    SDL_zero(event);
    event.type = type;
    event.key.key = mwheelsym;
    SDL_PushEvent(&event);

    mwheelsym = 0;
}

static void processEvent(SDL_Event *event)
{
    if (Touch_Event(event))
        return;
    IN_HandlePadDevice(event);

    switch (event->type)
    {
        // exit if the window is closed
        case SDL_EVENT_QUIT:
            Quit(NULL);

        // [FG] map mouse wheel to key presses
        case SDL_EVENT_MOUSE_WHEEL:
        {
            if (!MousePresent || !window_focused)
                break;

            if (event->wheel.y > 0)
            {
                mwheelsym = KEYD_MWHEELUP;
            }
            else
            {
                mwheelsym = KEYD_MWHEELDOWN;
            }
            // [FG] fake key press event
            SDL_zero(event->key);
            event->key.key = mwheelsym;
        } // [FG] fall through

        // check for keypresses
        case SDL_EVENT_KEY_DOWN:
        {
            if (ToggleFullScreenKeyShortcut(&event->key))
            {
                IN_ToggleFullScreen();
                return;
            }

            LastScan = event->key.key;
            SDL_Keymod mod = SDL_GetModState();
            if(Keyboard[sc_Alt])
            {
                if(LastScan==SDLK_F4)
                    Quit(NULL);
            }

            if(LastScan == SDLK_KP_ENTER) LastScan = SDLK_RETURN;
            else if(LastScan == SDLK_RALT) LastScan = SDLK_LALT;
            else if(LastScan == SDLK_RCTRL) LastScan = SDLK_LCTRL;
            else
            {
                if((mod & SDL_KMOD_NUM) == 0)
                {
                    switch(LastScan)
                    {
                        case SDLK_KP_2: LastScan = SDLK_DOWN; break;
                        case SDLK_KP_4: LastScan = SDLK_LEFT; break;
                        case SDLK_KP_6: LastScan = SDLK_RIGHT; break;
                        case SDLK_KP_8: LastScan = SDLK_UP; break;
                    }
                }
            }

            unsigned int sym = LastScan;
            if(sym >= 'a' && sym <= 'z')
                sym -= 32;  // convert to uppercase

            if(mod & (SDL_KMOD_SHIFT | SDL_KMOD_CAPS))
            {
                if(sym < lengthof(ShiftNames) && ShiftNames[sym])
                    LastASCII = ShiftNames[sym];
            }
            else
            {
                if(sym < lengthof(ASCIINames) && ASCIINames[sym])
                    LastASCII = ASCIINames[sym];
            }
            if(sym >= 'A' && sym <= 'Z' && !event->key.repeat)
            {
                typed[typedin++ % sizeof(typed)] = (char) sym;
                if(typedin - typedout > sizeof(typed))
                    typedout = typedin - sizeof(typed);
            }
            Keyboard[LastScan] = 1;
            if(LastScan == SDLK_PAUSE)
                Paused = true;
            break;
		}

        case SDL_EVENT_KEY_UP:
        {
            int key = event->key.key;
            if(key == SDLK_KP_ENTER) key = SDLK_RETURN;
            else if(key == SDLK_RALT) key = SDLK_LALT;
            else if(key == SDLK_RCTRL) key = SDLK_LCTRL;
            else
            {
                if((SDL_GetModState() & SDL_KMOD_NUM) == 0)
                {
                    switch(key)
                    {
                        case SDLK_KP_2: key = SDLK_DOWN; break;
                        case SDLK_KP_4: key = SDLK_LEFT; break;
                        case SDLK_KP_6: key = SDLK_RIGHT; break;
                        case SDLK_KP_8: key = SDLK_UP; break;
                    }
                }
            }

            Keyboard[key] = 0;
            break;
        }

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (MousePresent && window_focused)
            {
                I_HandleMouseEvent(event);
            }
            break;

        default:
            if (event->type >= SDL_EVENT_WINDOW_FIRST &&
                event->type <= SDL_EVENT_WINDOW_LAST &&
                event->window.windowID == SDL_GetWindowID(window))
            {
                HandleWindowEvent(event);
            }
            break;
    }
}

void IN_WaitAndProcessEvents()
{
    SDL_Event event;
    CheckSleep();
    if (IN_SteamDeck())
    {
        IN_UpdateGrab();
        IN_UpdateTouch();
    }
    // The callers poll the pad as well, so do not sleep until the next event.
    VL_KeepAlive();
    if(!SDL_WaitEventTimeout(&event, 5)) return;
    do
    {
        processEvent(&event);
    }
    while(SDL_PollEvent(&event));

    // [FG] fake key release event
    if (mwheelsym)
        mwheelkey(SDL_EVENT_KEY_UP);
}

void IN_ProcessEvents()
{
    SDL_Event event;

    CheckSleep();
    if (IN_SteamDeck())
    {
        IN_UpdateGrab();
        IN_UpdateTouch();
    }
    while (SDL_PollEvent(&event))
    {
        processEvent(&event);
    }

    // [FG] fake key release event
    if (mwheelsym)
        mwheelkey(SDL_EVENT_KEY_UP);
}


///////////////////////////////////////////////////////////////////////////
//
//	IN_Startup() - Starts up the Input Mgr
//
///////////////////////////////////////////////////////////////////////////
void
IN_Startup(void)
{
	if (IN_Started)
		return;

    IN_ClearKeysDown();

    if(!Gamepad)
        OpenFirstPad(param_joystickindex);

    // The focus event may have been handled by the game chooser already.
    window_focused = (SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS) != 0;

    IN_UpdateGrab();

    // I didn't find a way to ask libSDL whether a mouse is present, yet...
    MousePresent = true;

    IN_Started = true;
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_Shutdown() - Shuts down the Input Mgr
//
///////////////////////////////////////////////////////////////////////////
void
IN_Shutdown(void)
{
	if (!IN_Started)
		return;

    if(Gamepad)
    {
        SDL_CloseGamepad(Gamepad);
        Gamepad = NULL;
    }

	IN_Started = false;
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_ClearKeysDown() - Clears the keyboard array
//
///////////////////////////////////////////////////////////////////////////
void
IN_ClearKeysDown(void)
{
	LastScan = sc_None;
	LastASCII = key_None;
	typedout = typedin;
	Keyboard.clear();
}

// The next typed letter (capital), 0 = none
char IN_TypedLetter(void)
{
	return typedout == typedin ? 0 : typed[typedout++ % sizeof(typed)];
}


///////////////////////////////////////////////////////////////////////////
//
//	IN_ReadControl() - Reads the device associated with the specified
//		player and fills in the control info struct
//
///////////////////////////////////////////////////////////////////////////
void
IN_ReadControl(int player,ControlInfo *info)
{
	word		buttons;
	int			dx,dy;
	Motion		mx,my;

	dx = dy = 0;
	mx = my = motion_None;
	buttons = 0;

	IN_ProcessEvents();

    if (Keyboard[KbdDefs.upleft])
        mx = motion_Left,my = motion_Up;
    else if (Keyboard[KbdDefs.upright])
        mx = motion_Right,my = motion_Up;
    else if (Keyboard[KbdDefs.downleft])
        mx = motion_Left,my = motion_Down;
    else if (Keyboard[KbdDefs.downright])
        mx = motion_Right,my = motion_Down;

    if (Keyboard[KbdDefs.up])
        my = motion_Up;
    else if (Keyboard[KbdDefs.down])
        my = motion_Down;

    if (Keyboard[KbdDefs.left])
        mx = motion_Left;
    else if (Keyboard[KbdDefs.right])
        mx = motion_Right;

    if (Keyboard[KbdDefs.button0])
        buttons += 1 << 0;
    if (Keyboard[KbdDefs.button1])
    {
        buttons += 1 << 1;
    }

	dx = mx * 127;
	dy = my * 127;

	info->x = dx;
	info->xaxis = mx;
	info->y = dy;
	info->yaxis = my;
	info->button0 = (buttons & (1 << 0)) != 0;
	info->button1 = (buttons & (1 << 1)) != 0;
	info->button2 = (buttons & (1 << 2)) != 0;
	info->button3 = (buttons & (1 << 3)) != 0;
	info->dir = DirTable[((my + 1) * 3) + (mx + 1)];
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_WaitForKey() - Waits for a scan code, then clears LastScan and
//		returns the scan code
//
///////////////////////////////////////////////////////////////////////////
ScanCode
IN_WaitForKey(void)
{
	ScanCode	result;

	while ((result = LastScan)==0)
		IN_WaitAndProcessEvents();
	LastScan = 0;
	return(result);
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_WaitForASCII() - Waits for an ASCII char, then clears LastASCII and
//		returns the ASCII value
//
///////////////////////////////////////////////////////////////////////////
char
IN_WaitForASCII(void)
{
	char		result;

	while ((result = LastASCII)==0)
		IN_WaitAndProcessEvents();
	LastASCII = '\0';
	return(result);
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_Ack() - waits for a button or key press.  If a button is down, upon
// calling, it must be released for it to be recognized
//
///////////////////////////////////////////////////////////////////////////

boolean	btnstate[NUMBUTTONS];

void IN_StartAck(void)
{
    IN_ProcessEvents();
//
// get initial state of everything
//
	IN_ClearKeysDown();
	IN_ForgetTap();
	memset(btnstate, 0, sizeof(btnstate));

	int buttons = IN_JoyButtons() << 4;

	if(MousePresent)
		buttons |= IN_MouseButtons();

	for(int i = 0; i < NUMBUTTONS; i++, buttons >>= 1)
		if(buttons & 1)
			btnstate[i] = true;
}


boolean IN_CheckAck (void)
{
    IN_ProcessEvents();
//
// see if something has been pressed
//
	if(LastScan || IN_GetTap(NULL, NULL))
		return true;

	int buttons = IN_JoyButtons() << 4;

	if(MousePresent)
		buttons |= IN_MouseButtons();

	for(int i = 0; i < NUMBUTTONS; i++, buttons >>= 1)
	{
		if(buttons & 1)
		{
			if(!btnstate[i])
            {
                // Wait until button has been released
                do
                {
                    IN_WaitAndProcessEvents();
                    buttons = IN_JoyButtons() << 4;

                    if(MousePresent)
                        buttons |= IN_MouseButtons();
                }
                while(buttons & (1 << i));

				return true;
            }
		}
		else
			btnstate[i] = false;
	}

	return false;
}


void IN_Ack (void)
{
	IN_StartAck ();

    do
    {
        IN_WaitAndProcessEvents();
    }
	while(!IN_CheckAck ());
}


///////////////////////////////////////////////////////////////////////////
//
//	IN_UserInput() - Waits for the specified delay time (in ticks) or the
//		user pressing a key or a mouse button. If the clear flag is set, it
//		then either clears the key or waits for the user to let the mouse
//		button up.
//
///////////////////////////////////////////////////////////////////////////
boolean IN_UserInput(longword delay)
{
	longword	lasttime;

	lasttime = GetTimeCount();
	IN_StartAck ();
	do
	{
        IN_ProcessEvents();
		if (IN_CheckAck())
			return true;
        VL_Delay(5);
	} while (GetTimeCount() - lasttime < delay);
	return(false);
}

//===========================================================================

/*
===================
=
= IN_MouseButtons
=
===================
*/
int IN_MouseButtons (void)
{
	if (MousePresent)
		return INL_GetMouseButtons();
	else
		return 0;
}
