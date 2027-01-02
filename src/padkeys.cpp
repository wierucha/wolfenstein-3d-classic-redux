// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// What the directional pad of a controller does during the game. It depends on the game:
//
//              Wolfenstein 3D, Spear    Prototypes of 1992    Rise of the Triad    with Y held
//   up         map                      map                   map                  next ceiling
//   down       counter                  counter               textures on or off   next floor
//   left       -                        previous level        previous level       guard
//   right      -                        next level            next level           dog
//
// The map and the counter only react if they are switched on in the settings.
// A direction that was given to something else in the control menu is left alone.

#include "wl_def.h"
#include "burger.h"
#include "port.h"

enum { PADBIT_Y = 1 << 3, PADBIT_UP = 1 << 12, PADBIT_RIGHT = 1 << 13, PADBIT_DOWN = 1 << 14, PADBIT_LEFT = 1 << 15 };

boolean counterhidden;                  // with the directional pad, the setting stays on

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

static int held;

// Something that is still held from a menu does not count
void Pad_Release (void)
{
    held = ~0;
}

// Returns true if the map was opened
boolean Pad_CheckKeys (void)
{
    const int buttons = joystickenabled ? IN_JoyButtons () : 0;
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

    if ((pressed & PADBIT_UP) && port_map)
    {
        Map_Show ();
        return true;
    }
    if (pressed & PADBIT_DOWN)
    {
        if (ROTT)
            Rott_NextPlaneMode ();
        else if (port_counter)
            counterhidden = !counterhidden;
    }
    else if ((pressed & (PADBIT_LEFT | PADBIT_RIGHT)) && (ROTT || PROTO))
        changelevel (pressed & PADBIT_LEFT ? -1 : 1);
    return false;
}
