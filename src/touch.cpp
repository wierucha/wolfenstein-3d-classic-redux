// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Taps on a touchscreen and the touchpads of controllers.
//
// Steam turns the touchscreen and the right touchpad of the Steam Deck into one mouse. A tap moves it to another place
// at once and presses the button right after that, a finger on the touchpad moves it in many small steps.

#include "wl_def.h"
#include "port.h"

#define MS          SDL_NS_PER_MS
#define TAPLIFE     (600 * MS)      // nobody asked for it: forget it

static Uint64 taptime;
static int tapx, tapy;

static float lastx, lasty;          // of the mouse
static Uint64 lastmove;
static bool jumped, fingerdown;

static float swiped;                // on the touchpad of a controller, 1 = the whole width
static float swipex;

// Window coordinates to the ones of the original screen
static void settap (float x, float y)
{
    float rx, ry;
    int width, height;

    if (!SDL_RenderCoordinatesFromWindow (renderer, x, y, &rx, &ry)
        || !SDL_GetRenderLogicalPresentation (renderer, &width, &height, NULL) || !height)
        return;
    tapx = (int) ((rx - screenXofs) / scaleFactor);
    tapy = (int) ((ry * screenHeight / height - screenYofs) / scaleFactor);
    taptime = SDL_GetTicksNS ();
}

boolean IN_GetTap (int *x, int *y)
{
    if (!taptime || SDL_GetTicksNS () - taptime > TAPLIFE)
        return false;
    taptime = 0;
    if (x)
        *x = tapx;
    if (y)
        *y = tapy;
    return true;
}

void IN_ForgetTap (void)
{
    taptime = 0;
}

// The mouse has a place on the screen then.
boolean IN_TouchMenus (void)
{
    return IN_SteamDeck () && (menuactive || Paused || !ingame || demoplayback);
}

boolean IN_FingerDown (void)
{
    return fingerdown;
}

static void middle (void)
{
    int width, height;

    if (!IN_TouchMenus () || !SDL_GetWindowSize (window, &width, &height))
        return;
    lastx = (float) (width / 2);
    lasty = (float) (height / 2);
    SDL_WarpMouseInWindow (window, lastx, lasty);
}

// The touchpad could not move the mouse any further at the edge of the screen.
void IN_UpdateTouch (void)
{
    int width, height;

    if (fingerdown || !IN_TouchMenus () || SDL_GetTicksNS () - lastmove < 150 * MS
        || !SDL_GetWindowSize (window, &width, &height))
        return;
    if (lastx < width / 6 || lastx > width * 5 / 6 || lasty < height / 6 || lasty > height * 5 / 6)
        middle ();
}

static bool mousemoved (const SDL_MouseMotionEvent &event)
{
    const float distance = SDL_max (fabsf (event.x - lastx), fabsf (event.y - lasty));
    const bool idle = event.timestamp - lastmove > 100 * MS;

    if (distance < 1 || fingerdown)
    {
        SDL_GetRelativeMouseState (NULL, NULL);     // the way to the middle or a finger that slides
        return true;
    }
    lastx = event.x;
    lasty = event.y;
    lastmove = event.timestamp;
    jumped = idle && distance > 2;
    if (jumped && distance > 24)
        SDL_GetRelativeMouseState (NULL, NULL);
    return false;
}

// Returns true if nobody else needs the event.
bool Touch_Event (const SDL_Event *event)
{
    switch (event->type)
    {
        case SDL_EVENT_FINGER_DOWN:
        {
            int width, height;

            if (SDL_GetWindowSize (window, &width, &height))
                settap (event->tfinger.x * width, event->tfinger.y * height);
            return true;
        }

        case SDL_EVENT_MOUSE_MOTION:
            if (event->motion.which == SDL_TOUCH_MOUSEID)
                return true;
            return IN_TouchMenus () && mousemoved (event->motion);

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (event->button.which == SDL_TOUCH_MOUSEID)
                return true;
            if (!IN_TouchMenus () || event->button.button != SDL_BUTTON_LEFT || !jumped
                || event->button.timestamp - lastmove > 80 * MS)
                return false;
            jumped = false;
            fingerdown = true;
            settap (event->button.x, event->button.y);
            return true;

        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (event->button.which == SDL_TOUCH_MOUSEID)
                return true;
            if (!fingerdown || event->button.button != SDL_BUTTON_LEFT)
                return false;
            fingerdown = false;
            middle ();
            return true;

        // Only controllers that are not under the control of Steam send these. The last touchpad is the right one.
        case SDL_EVENT_GAMEPAD_TOUCHPAD_DOWN:
        case SDL_EVENT_GAMEPAD_TOUCHPAD_MOTION:
            if (event->gtouchpad.finger == 0 && IN_IsActivePad (event->gtouchpad.which)
                && event->gtouchpad.touchpad == IN_Touchpads () - 1)
            {
                if (event->type == SDL_EVENT_GAMEPAD_TOUCHPAD_MOTION)
                    swiped += event->gtouchpad.x - swipex;
                swipex = event->gtouchpad.x;
            }
            return true;

        default:
            return false;
    }
}

// How far to turn, in degrees
float IN_TouchpadTurn (void)
{
    const float turn = swiped * 36 * port_touchpad;

    swiped = 0;
    return joystickenabled ? turn : 0;
}

// The same speed for the touchpad that Steam shows as a mouse
int IN_TouchpadMouse (int move)
{
    static int rest;

    rest += move * port_touchpad;
    move = rest / 5;
    rest -= move * 5;
    return move;
}
