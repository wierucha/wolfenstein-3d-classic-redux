// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// What the directional pad of a controller does during the game. It depends on the game:
//
//              Wolfenstein 3D, Spear    Prototypes of 1992    Rise of the Triad    with Y held
//   up         map                      map                   map                  next ceiling
//   down       counter                  counter               textures on or off   next floor
//   left       easier pickups           previous level        previous level       guard
//   right      crosshair                next level            next level           dog
//
// A direction that was given to something else in the control menu is left alone.

#include "wl_def.h"
#include "port.h"

enum { PADBIT_Y = 1 << 3, PADBIT_UP = 1 << 12, PADBIT_RIGHT = 1 << 13, PADBIT_DOWN = 1 << 14, PADBIT_LEFT = 1 << 15 };

static void toggle (int *value, const char *key, const char *name)
{
    char text[40];

    *value = !*value;
    if (key)
        Port_SaveSetting (key, *value);
    snprintf (text, sizeof(text), "%s %s", name, *value ? "on" : "off");
    Notice (text);
}

// Goes to the next or previous level that is there and has a place for the player. Loads maps on the
// way, so the level that runs has to end here.
static void changelevel (int step)
{
    const int levels = ROTT ? 60 + ROTTLEVELS : PROTOMARCH ? 10 : 30;
    const int old = gamestate.episode * 10 + gamestate.mapon;
    int level = old;
    char text[40];

    do
    {
        level = (level + step + levels) % levels;
        if (!CA_LevelExists (level))
            continue;

        CA_CacheMap (level);
        for (int i = 0; i < MAPSIZE * MAPSIZE; i++)
            if (mapsegs[1][i] >= 19 && mapsegs[1][i] <= 22)
            {
                gamestate.episode = level / 10;
                gamestate.mapon = level % 10;
                gamestate.keys = 0;
                playstate = ex_warped;
                snprintf (text, sizeof(text), "Level %d", level + 1);
                Notice (text);
                return;
            }
    }
    while (level != old);

    playstate = ex_warped;
}

// Returns true if the map was opened
boolean Pad_CheckKeys (void)
{
    static int held;
    static Uint64 last;
    const Uint64 now = SDL_GetTicks ();
    const int buttons = joystickenabled ? IN_JoyButtons () : 0;

    // Something that is still held from a menu does not count
    if (now - last > 250)
        held = buttons;
    last = now;

    int pressed = buttons & ~held;
    held = buttons;
    for (int i = 12; i < 16; i++)
        if (buttonjoy[i] != bt_nobutton)
            pressed &= ~(1 << i);
    if (gamestate.victoryflag)
        return false;

    if (ROTT && (buttons & PADBIT_Y) && buttonjoy[3] == bt_nobutton)
    {
        if (pressed & PADBIT_UP)
            Keyboard[sc_C] = true;
        if (pressed & PADBIT_DOWN)
            Keyboard[sc_F] = true;
        if (pressed & PADBIT_LEFT)
            Keyboard[sc_M] = true;
        if (pressed & PADBIT_RIGHT)
            Keyboard[sc_L] = true;
        return false;
    }

    if (pressed & PADBIT_UP)
    {
        if (port_map)
        {
            Map_Show ();
            return true;
        }
        Notice ("The map is off, see Settings");
    }
    else if (pressed & PADBIT_DOWN)
    {
        if (ROTT)
            Rott_NextPlaneMode ();
        else
            toggle (&port_counter, "counter", "Counter");
    }
    else if (pressed & (PADBIT_LEFT | PADBIT_RIGHT))
    {
        if (ROTT || PROTO)
            changelevel (pressed & PADBIT_LEFT ? -1 : 1);
        else if (pressed & PADBIT_LEFT)
            toggle (&port_easypickups, "easypickups", "Easier pickups");
        else
        {
            int on = crosshair;
            toggle (&on, NULL, "Crosshair");
            crosshair = on;
        }
    }
    return false;
}

// For the help in the settings
void Pad_Help (char *first, char *second, size_t size)
{
    snprintf (first, size, "\xec map   \xee %s", ROTT ? "textures" : "counter");
    snprintf (second, size, ROTT || PROTO ? "\xef previous level   \xed next level" : "\xef pickups   \xed crosshair");
}
