// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// The rules of the Macintosh and the Super Nintendo versions: enemies, weapons, items and the order of the
// levels. The time in these games is counted in 60 steps a second, here it is 70. Everything else works like
// on the PC, so the menus, saved games, map and controllers are the same ones.

#include <math.h>
#include <map>
#include <string>

#include "wl_def.h"
#include "port.h"
#include "burger.h"

extern int32_t thrustspeed;
void T_Ghosts (objtype *ob);
void Cmd_Use (void);
void ControlMovement (objtype *ob);

bdata_t bdata;
bstate_t bstate;
int textureshift = 6;
static byte swapped[256];              // new numbers of the colors

#define TICS(n)      (n)                        // the clock runs with 60 Hz, see TickBase
#define SPEED(n)     ((n) * 256)                // from 1/256 of a tile in 1/60 of a second
#define SPEED4(n)    ((n) * 64)                 // the same in 1/15 of a second
#define BITERANGE    ((SNESGAME ? 450 : 350) << 8)
#define EXTRALIFE    (MACFULL ? 40000 : 20000)
#define KNIFERANGE   ((MACFULL ? 240 : 480) << 8)
#define HITRANGE     (120 << 8)
#define MISSILESPEED (SNESGAME ? 191 * 64 : 51 * 256)
#define SHOTTICS     (SNESGAME ? 8 : 6)

/*
=============================================================================

                                STATES

=============================================================================
*/

enum { F_GUARD, F_OFFICER, F_SS, F_DOG, F_MUTANT, F_HANS, F_SCHABBS, F_TRANS, F_UBER, F_DEATHKNIGHT, F_MECHAHITLER,
       F_HITLER, NUMFOES, F_GHOST = 13 };

enum action_t { A_NONE, A_TARGET, A_SHOOT, A_BITE, A_THROW, A_LAUNCH, A_MORPH, A_STEP, A_WIN, A_SCREAM, A_THUD, A_BURST, A_DRAIN };

typedef struct { char frame, tics, action; } step_t;    // no tics = the end of the list

// The pictures of an enemy: attack, walk (4), pain (if there is one), death (3)
typedef struct
{
    classtype obclass;
    int sprite, attacks, walks, pains, deaths;          // walks to deaths: first picture of them, -1 = none
    int points, speed, reaction, hitpoints;
    int sight, scream;
    char walktics[4];
    step_t attack[10], death[5];
} foe_t;

static const foe_t foes[NUMFOES] =
{
    { guardobj, B_GUARD, 3, 3, 7, 8, 100, 5, 15, 6, BS_SIGHT, BS_DIE, {12, 12, 12, 12},
      { {0, 16, A_NONE}, {1, 16, A_NONE}, {2, 16, A_SHOOT} },
      { {7, 8, A_NONE}, {8, 8, A_SCREAM}, {9, 8, A_THUD}, {10, 0, A_NONE} } },
    { officerobj, B_OFFICER, 3, 3, 7, 8, 400, 10, 1, 12, BS_SIGHT, BS_DIE, {12, 8, 12, 8},
      { {0, 8, A_NONE}, {1, 8, A_NONE}, {2, 16, A_SHOOT} },
      { {7, 8, A_NONE}, {8, 8, A_SCREAM}, {9, 8, A_THUD}, {10, 0, A_NONE} } },
    { ssobj, B_SS, 3, 3, 7, 8, 500, 6, 7, 25, BS_SIGHT, BS_DIE, {20, 20, 20, 20},
      { {0, 20, A_NONE}, {1, 20, A_NONE}, {2, 8, A_SHOOT}, {1, 8, A_NONE}, {2, 8, A_SHOOT}, {1, 8, A_NONE},
        {2, 8, A_SHOOT}, {1, 8, A_NONE}, {2, 8, A_SHOOT} },
      { {7, 8, A_NONE}, {8, 8, A_SCREAM}, {9, 8, A_THUD}, {10, 0, A_NONE} } },
    { dogobj, B_DOG, 3, 3, -1, 7, 200, 9, 7, 1, BS_DOGBARK, BS_DOGDIE, {8, 8, 8, 8},
      { {0, 8, A_NONE}, {1, 8, A_NONE}, {2, 20, A_BITE}, {3, 8, A_NONE} },
      { {7, 8, A_NONE}, {8, 8, A_SCREAM}, {9, 8, A_THUD}, {9, 0, A_NONE} } },
    { mutantobj, B_MUTANT, 3, 3, 7, 8, 400, 7, 1, 18, -1, BS_DIE, {16, 16, 16, 16},
      { {0, 8, A_NONE}, {1, 20, A_SHOOT}, {0, 8, A_NONE}, {2, 20, A_SHOOT} },
      { {7, 8, A_NONE}, {8, 8, A_SCREAM}, {9, 8, A_THUD}, {10, 0, A_NONE} } },
    { bossobj, B_HANS, 3, 3, -1, 7, 5000, 7, 1, 250, BS_GUTEN, BS_DIE, {20, 20, 20, 20},
      { {0, 40, A_NONE}, {1, 12, A_SHOOT}, {2, 12, A_SHOOT}, {1, 12, A_SHOOT}, {2, 12, A_SHOOT}, {1, 12, A_SHOOT}, {2, 12, A_SHOOT} },
      { {7, 16, A_SCREAM}, {8, 16, A_THUD}, {9, 0, A_NONE} } },
    { schabbobj, B_SCHABBS, 2, 2, -1, 6, 5000, 5, 1, 350, BS_SHITHEAD, BS_DIE, {20, 20, 20, 20},
      { {0, 28, A_NONE}, {1, 12, A_THROW} },
      { {6, 16, A_SCREAM}, {7, 16, A_THUD}, {8, 0, A_NONE} } },
    { transobj, B_TRANS, 3, 3, -1, 7, 5000, 7, 1, 300, BS_GUTEN, BS_DIE, {20, 20, 20, 20},
      { {0, 48, A_NONE}, {1, 12, A_SHOOT}, {2, 12, A_SHOOT}, {1, 12, A_SHOOT}, {2, 12, A_SHOOT}, {1, 12, A_SHOOT}, {2, 12, A_SHOOT} },
      { {7, 16, A_SCREAM}, {8, 16, A_THUD}, {9, 0, A_NONE} } },
    { uberobj, B_UBER, 4, 4, -1, 8, 5000, 8, 1, 400, BS_DOGBARK, BS_DIE, {12, 12, 12, 12},
      { {0, 40, A_NONE}, {1, 8, A_SHOOT}, {2, 8, A_SHOOT}, {1, 8, A_SHOOT}, {2, 8, A_SHOOT}, {1, 8, A_SHOOT}, {2, 8, A_SHOOT} },
      { {8, 16, A_SCREAM}, {9, 16, A_THUD}, {10, 0, A_NONE} } },
    { deathobj, B_DKNIGHT, 4, 4, -1, 8, 5000, 7, 1, 450, BS_COMEHERE, BS_DIE, {20, 20, 20, 20},
      { {0, 28, A_NONE}, {1, 12, A_LAUNCH}, {3, 12, A_SHOOT}, {2, 12, A_LAUNCH}, {3, 12, A_SHOOT} },
      { {8, 16, A_SCREAM}, {9, 16, A_THUD}, {10, 0, A_NONE} } },
    { mechahitlerobj, B_MHITLER, 3, 7, 3, -1, 5000, 7, 1, 500, BS_SHIT, BS_DIE, {20, 20, 20, 20},
      { {0, 28, A_NONE}, {1, 8, A_SHOOT}, {2, 8, A_SHOOT}, {1, 8, A_SHOOT}, {2, 8, A_SHOOT}, {1, 8, A_SHOOT}, {2, 8, A_SHOOT} },
      { {0, 0, A_NONE} } },
    { realhitlerobj, B_HITLER, 3, 3, -1, 7, 5000, 10, 1, 500, BS_HITLERSEE, BS_DIE, {12, 8, 12, 8},
      { {0, 28, A_NONE}, {1, 8, A_SHOOT}, {2, 8, A_SHOOT}, {1, 8, A_SHOOT}, {2, 8, A_SHOOT} },
      { {7, 16, A_SCREAM}, {8, 16, A_NONE}, {9, 120, A_THUD}, {9, 0, A_WIN} } }
};

// Some of them are different on the Super Nintendo: the speed in 1/15 of a second, the hit points and the voice
static const struct { int speed, betaspeed, hitpoints, betahitpoints, sight, sight2; } snesfoes[NUMFOES] =
{
    { 20, 20, 6, 6, BS_SIGHT, BS_SEEGUARD }, { 40, 40, 12, 12, BS_SIGHT2, BS_SEEOFFICER },
    { 25, 25, 25, 25, BS_SIGHT3, BS_SEESS }, { 64, 64, 1, 1, BS_DOGBARK, BS_DOGBARK }, { 30, 30, 18, 18, -1, -1 },
    { 30, 30, 250, 250, BS_GUTEN, BS_GUTEN }, { 20, 20, 350, 300, BS_SHITHEAD, BS_SHITHEAD },
    { 30, 30, 300, 350, BS_GUTEN, BS_GUTEN }, { 35, 40, 400, 400, BS_SEEUBER, BS_SEEUBER },
    { 30, 30, 450, 450, BS_COMEHERE, BS_COMEHERE }, { 30, 30, 500, 500, BS_HITLERSEE, BS_HITLERSEE },
    { 40, 40, 500, 500, BS_HITLERSEE, BS_HITLERSEE }
};

static int32_t speedof (int foe)
{
    if (!SNESGAME)
        return SPEED (foes[foe].speed);
    return SPEED4 (Snes_IsBeta () ? snesfoes[foe].betaspeed : snesfoes[foe].speed);
}

static int hitpointsof (int foe)
{
    return !SNESGAME ? foes[foe].hitpoints : Snes_IsBeta () ? snesfoes[foe].betahitpoints : snesfoes[foe].hitpoints;
}

// The states of the PC enemies are not needed, so these take their places.
static struct { int stand, ready, walk, attack, pain, death; } first[NUMFOES];
static int s_missile, s_rocketboom, s_enemymissile, s_flame, s_flameboom, s_needleb, s_armor, s_ghosts, laststate;
static byte entry[numstates];

static void B_Stand (objtype *ob);
static void B_Chase (objtype *ob);
static void B_Missile (objtype *ob);
static void B_Ghost (objtype *ob);
static void act (objtype *ob);
static bool deadend (void);

static int newstate (int shape, int time, statefunc think, int action, int next)
{
    const int number = laststate++;

    if (number >= numstates)
    {
        Quit ("Too many states!");
        return 0;
    }
    states[number].rotate = false;
    states[number].shapenum = (short) shape;
    states[number].tictime = (short) TICS (time);
    states[number].think = think;
    states[number].action = time ? (statefunc) act : NULL;
    states[number].next = (statenum_t) (next < 0 ? number + 1 : next);
    entry[number] = (byte) action;
    return number;
}

static void makestates (void)
{
    int morph = 0;

    laststate = s_attack + 1;
    for (int i = 0; i < NUMFOES; i++)
    {
        const foe_t &foe = foes[i];

        first[i].stand = newstate (foe.sprite + foe.walks + 3, 0, (statefunc) B_Stand, A_NONE, laststate);
        first[i].ready = newstate (foe.sprite, 1, NULL, A_NONE, -1);
        first[i].walk = laststate;
        for (int j = 0; j < 4; j++)
            newstate (foe.sprite + foe.walks + j, foe.walktics[j], (statefunc) B_Chase,
                      i == F_MECHAHITLER && !(j & 1) ? A_STEP : A_TARGET, j < 3 ? -1 : first[i].walk);
        first[i].attack = laststate;
        states[first[i].ready].next = (statenum_t) laststate;
        // The first bosses of the beta are faster
        const bool quick = Snes_IsBeta () && (i == F_HANS || i == F_TRANS || i == F_UBER);
        for (int j = 0; foe.attack[j].tics; j++)
            newstate (foe.sprite + foe.attack[j].frame, quick ? j ? 8 : 24 : foe.attack[j].tics, NULL, foe.attack[j].action,
                      foe.attack[j + 1].tics ? -1 : first[i].walk);
        first[i].pain = 0;
        if (i == F_MECHAHITLER)
        {
            // The armor breaks and the man runs out of it
            first[i].pain = laststate;
            for (int j = 0; j < 3; j++)
                newstate (foe.sprite + 3 + j, 12, NULL, A_NONE, -1);
            morph = newstate (B_HITLER + 6, 8, NULL, A_MORPH, -1);
        }
        else if (foe.pains >= 0)
            first[i].pain = newstate (foe.sprite + foe.pains, i == F_GUARD ? 12 : 8, NULL, A_NONE, first[i].walk);
        first[i].death = laststate;
        for (int j = 0; i != F_MECHAHITLER; j++)
        {
            const bool end = foe.death[j].tics == 0;

            newstate (foe.sprite + foe.death[j].frame, SNESGAME ? SDL_min (foe.death[j].tics, 40) : foe.death[j].tics, NULL, foe.death[j].action, end ? laststate : -1);
            if (end)
                break;
        }
    }
    states[morph].next = (statenum_t) first[F_HITLER].walk;
    first[F_MECHAHITLER].death = first[F_HITLER].death;

    s_missile = newstate (B_MISSILE, 0, (statefunc) B_Missile, A_NONE, laststate);
    s_rocketboom = newstate (B_MISSBOOM, 16, NULL, A_NONE, s_null);
    s_enemymissile = newstate (B_ENMISSILE, 0, (statefunc) B_Missile, A_NONE, laststate);
    s_flame = newstate (B_FIREBALL, 0, (statefunc) B_Missile, A_NONE, laststate);
    s_flameboom = newstate (B_FIREBOOM, 8, NULL, A_NONE, s_null);
    s_needleb = newstate (B_NEEDLE, 0, (statefunc) B_Missile, A_NONE, laststate);
    s_armor = newstate (B_MHITLER + 6, 0, NULL, A_NONE, laststate);
    s_ghosts = laststate;
    for (int i = 0; i < 4; i++)
        newstate (B_GHOST + i, MACGAME ? 20 : 0, (statefunc) B_Ghost, MACGAME ? A_DRAIN : A_NONE, laststate);
}

/*
=============================================================================

                                ENEMIES

=============================================================================
*/

// Voices and shots never sound quite the same on the Super Nintendo.
static bool evenpitch;

static double randompitch (int number)
{
    if (evenpitch)
        return 1;

    switch (number)
    {
        case BS_SIGHT: case BS_SIGHT2: case BS_SIGHT3: case BS_SEEGUARD: case BS_SEEOFFICER: case BS_SEESS: case BS_DOGBARK:
        case BS_SEEUBER: case BS_GUTEN: case BS_SHITHEAD: case BS_COMEHERE: case BS_HITLERSEE: case BS_DIE: case BS_DIE2:
        case BS_DIEBOSS: case BS_DIEMUTANT: case BS_DOGDIE: case BS_PISTOL: case BS_BIGGUN: case BS_MACHINEGUN: case BS_CHAINGUN:
        {
            const double pitch = number == BS_MACHINEGUN || number == BS_SIGHT3 || number == BS_SEESS || number == BS_DIEBOSS ? 0x440
                : number == BS_CHAINGUN || number == BS_DOGBARK ? 0x700 : 0x560;

            return (pitch - 0x80 + US_RndT ()) / pitch;
        }
    }
    return 1;
}

// With the table of the original for the 15 x 15 tiles around the player
void Burger_SoundAt (int number, int32_t x, int32_t y, int source)
{
    const byte *const table = Snes_StereoTable ();
    const double angle = player->angle * M_PI / 180, dx = x - player->x, dy = player->y - y;
    const double ahead = dx * cos (angle) + dy * sin (angle), side = dx * sin (angle) - dy * cos (angle);
    const int row = SDL_clamp ((int) floor ((7.5 * TILEGLOBAL - ahead) / TILEGLOBAL), 0, 14);
    const int column = SDL_clamp ((int) floor ((side + 7.5 * TILEGLOBAL) / TILEGLOBAL), 0, 14);

    burgersource = source;
    SD_PlayBurgerSound (number, table ? table[row * 15 + 14 - column] : 8, table ? table[row * 15 + column] : 8, randompitch (number));
}

int Burger_SoundSource (int number)
{
    switch (number)
    {
        case BS_KNIFE: case BS_KNIFEMISS: case BS_PISTOL: case BS_MACHINEGUN: case BS_CHAINGUN: case BS_FLAME: case BS_ROCKET:
            return 2;
        case BS_PUSHWALL:
            return 3;
        case BS_OUCH: case BS_OUCH2: case BS_PLAYERDIE: case BS_LOCKED:
            return 4;
    }
    return 1;
}

static void sound (int number, objtype *ob)
{
    if (number < 0)
    {
        if (SNESGAME)
            US_RndT ();                         // the pitch of the shout that the mutants do not have
        return;
    }
    // The Macintosh plays all sounds in the middle, the Super Nintendo those that no door is in front of.
    if (ob && SNESGAME)
    {
        if (AreaByPlayer (ob->areanumber))
            Burger_SoundAt (number, ob->x, ob->y, 0x100 + (int) (ob - objlist));
        else
            randompitch (number);
    }
    else if (SNESGAME)
    {
        burgersource = Burger_SoundSource (number);
        SD_PlayBurgerSound (number, 8, 8, randompitch (number));
    }
    else
        SD_PlaySound ((soundnames) (BURGERSOUND + number));
}

// Multiplies like the console, with 8 bits behind the point
static int fixedmul (int a, int b)
{
    const int value = abs (a) * abs (b) >> 8;

    return (a < 0) != (b < 0) ? -value : value;
}

// Nobody sees through the places that a push wall has left, only the player. The full game for the Macintosh is the
// first one without this mistake.
static byte sightblocked[MAPSIZE][MAPSIZE];

void Burger_BlockSight (int x, int y)
{
    if (!MACFULL)
        sightblocked[x][y] = 1;
}

// The line between an enemy and the player on the Super Nintendo, first the walls to the left and right, then the
// others. It always goes from the smaller to the larger coordinate, so the rounding is a bit different from the PC.
static bool snesline (int x1, int y1, int x2, int y2, bool turned)
{
    if (x1 >> 8 == x2 >> 8)
        return true;
    if (x1 > x2)
    {
        std::swap (x1, x2);
        std::swap (y1, y2);
    }
    if (y2 - y1 >= 16 * 256 || x2 - x1 >= 16 * 256)
        return false;

    const int step = (y2 - y1) * 256 / (x2 - x1);
    int place = y1 + fixedmul (step, (256 - (x1 & 255)) & 255);

    for (int x = (x1 >> 8) + 1; x <= x2 >> 8; x++, place += step)
    {
        const int y = place >> 8 & (MAPSIZE - 1);
        const int tile = turned ? tilemap[y][x] : tilemap[x][y];

        if (!tile && !(turned ? sightblocked[y][x] : sightblocked[x][y]))
            continue;
        if (!(tile & 0x80))
            return false;
        // The first way uses the middle of the step behind it, the other one rounds down
        const int middle = turned ? place + step - (step >> 1) : place + step - step / 2;
        if ((middle & 255) > doorposition[tile & 0x7f] >> 8)
            return false;
    }
    return true;
}

static bool solidtile (int x, int y, bool turned)
{
    x &= MAPSIZE - 1;
    y &= MAPSIZE - 1;
    return (turned ? tilemap[y][x] | sightblocked[y][x] : tilemap[x][y] | sightblocked[x][y]) != 0;
}

// On the Macintosh nobody sees through a door before it is completely open. The line looks at the tiles on the side of
// the enemy, so his own is one of them.
static bool macline (int x1, int y1, int x2, int y2, bool turned)
{
    if (x1 >> 8 == x2 >> 8)
        return true;

    const bool back = x1 > x2;
    int x = (x1 >> 8), last = (x2 >> 8) - 1;

    if (back)
    {
        x = (x2 >> 8) + 1;
        last = x1 >> 8;
        std::swap (x1, x2);
        std::swap (y1, y2);
    }
    if (abs (y2 - y1) >= 16 * 256 || x2 - x1 >= 16 * 256)
        return false;

    const int step = (y2 - y1) * 256 / (x2 - x1);
    int place = y1 + (step * (-x1 & 255) >> 8);

    for (; x <= last; x++, place += step)
    {
        const int y = place >> 8 & (MAPSIZE - 1), tile = turned ? tilemap[y][x] : tilemap[x][y];

        if (!solidtile (x, y, turned))
            continue;
        if (!(tile & 0x80))
            return false;
        const doorobj_t &door = doorobjlist[tile & 0x7f];
        if (door.action != dr_open && door.action != dr_wedged)
            return false;
    }
    return true;
}

// The enemies of the beta do not look past corners: the line has to be an eighth of a tile away from the next wall.
// It only knows quarters of a tile.
static bool betaline (int x1, int y1, int x2, int y2, bool turned)
{
    x1 &= ~63;
    y1 &= ~63;
    x2 &= ~63;
    y2 &= ~63;
    if (x1 >> 8 == x2 >> 8)
        return true;
    if (x1 > x2)
    {
        std::swap (x1, x2);
        std::swap (y1, y2);
    }
    if (y2 - y1 >= 16 * 256 || x2 - x1 >= 16 * 256)
        return false;

    const int step = (y2 - y1) * 4 / ((x2 - x1) >> 6);
    int place = y1 + fixedmul (step, 256 - (x1 & 255));

    for (int x = (x1 >> 8) + 1; x <= x2 >> 8; x++)
    {
        const int y = place >> 8 & 255, part = place & 255;

        place += step;
        if ((part < 32 && solidtile (x, y - 1, turned)) || (part > 224 && solidtile (x, y + 1, turned)))
            return false;
        if (!solidtile (x, y, turned))
            continue;
        const int tile = turned ? tilemap[y & (MAPSIZE - 1)][x] : tilemap[x][y & (MAPSIZE - 1)];
        if (!(tile & 0x80) || ((place - (turned ? step >> 1 : step / 2)) & 255) > doorposition[tile & 0x7f] >> 8)
            return false;
    }
    return true;
}

// No enemy sees farther than 16 tiles.
static bool insight (objtype *ob)
{
    if (SNESGAME)
    {
        const int x1 = ob->x >> 8, y1 = ob->y >> 8, x2 = player->x >> 8, y2 = player->y >> 8;

        if (Snes_IsBeta ())
            return betaline (x1, y1, x2, y2, false) && betaline (y1, x1, y2, x2, true);
        return snesline (x1, y1, x2, y2, false) && snesline (y1, x1, y2, x2, true);
    }

    const int x1 = ob->x >> 8, y1 = ob->y >> 8, x2 = player->x >> 8, y2 = player->y >> 8;
    return macline (x1, y1, x2, y2, false) && macline (y1, x1, y2, x2, true);
}

static int distance (const objtype *ob)
{
    return SDL_max (abs (ob->x - player->x), abs (ob->y - player->y));
}

static void setstate (objtype *ob, int state)
{
    ob->state = &states[state];
    ob->ticcount = ob->state->tictime;
}

static void sighting (objtype *ob)
{
    static const int voices[4] = { BS_SIGHT, BS_SIGHT2, BS_SIGHT3, BS_SIGHT4 };
    const foe_t &foe = foes[ob->temp1];

    if (SNESGAME)
    {
        // The people have two shouts, the bosses are always loud
        const int first = snesfoes[ob->temp1].sight, second = snesfoes[ob->temp1].sight2;
        const int voice = first == second || Snes_IsBeta () || US_RndT () < 128 ? first : second;

        sound (voice, ob->temp1 >= F_HANS ? NULL : ob);
    }
    else
        sound (foe.sight != BS_SIGHT ? foe.sight : voices[US_RndT () & 3], ob);
    setstate (ob, first[ob->temp1].walk);
    ob->flags |= FL_ATTACKMODE;
    ob->active = ac_allways;
    ob->hidden = true;                          // the first steps go straight to the player, see target
    ob->speed = speedof (ob->temp1);
    if (ob->distance < 0)
        ob->distance = 0;                       // ignore the door opening command
}

static void B_Stand (objtype *ob)
{
    if (ob->temp2)
    {
        ob->temp2 -= (short) tics;
        if (ob->temp2 > 0)
            return;
        ob->temp2 = 0;
        if (ob->flags & FL_AMBUSH)
        {
            if (!insight (ob))
            {
                ob->temp2 = 1;                  // ready, but it does not come out yet
                return;
            }
            ob->flags &= ~FL_AMBUSH;
        }
        sighting (ob);
        if (!SNESGAME)
            return;                             // the console goes on and takes another random number
    }
    if (AreaByPlayer (ob->areanumber) && (madenoise || insight (ob)))
        ob->temp2 = (short) (MACFULL && gamestate.difficulty >= gd_medium ? 1
                             : (US_RndT () & foes[ob->temp1].reaction) * 4 + (SNESGAME ? 4 : 1));
}

static void choosedir (objtype *ob)
{
    if (ob->hidden)
        SelectChaseDir (ob);
    else
        SelectDodgeDir (ob);
}

static void walk (objtype *ob)
{
    int32_t move;

    if (ob->dir == nodir)
    {
        choosedir (ob);
        if (ob->dir == nodir)
            return;                             // object is blocked in
    }

    move = ob->speed * tics;
    while (move)
    {
        if (ob->distance < 0)
        {
            // waiting for a door to open
            OpenDoor (-ob->distance - 1);
            if (doorobjlist[-ob->distance - 1].action != dr_open)
                return;
            ob->distance = TILEGLOBAL;
            LeaveDoorway (ob);
        }
        if (move < ob->distance)
        {
            MoveObj (ob, move);
            break;
        }

        ob->x = ((int32_t) ob->tilex << TILESHIFT) + TILEGLOBAL / 2;
        ob->y = ((int32_t) ob->tiley << TILESHIFT) + TILEGLOBAL / 2;
        move -= ob->distance;
        choosedir (ob);
        if (ob->dir == nodir)
            return;
    }
}

static void B_Chase (objtype *ob)
{
    if (!gamestate.victoryflag)
        walk (ob);
}

// They come for the player and nothing stops them.
static void B_Ghost (objtype *ob)
{
    ob->hidden = false;
    if (MACGAME)
    {
        B_Chase (ob);                   // they walk like the others and hurt the player when they are near, see A_DRAIN
        return;
    }
    if (ob->dir == nodir)
        SelectChaseDir (ob);
    if (ob->dir != nodir)
        T_Ghosts (ob);
}

static void target (objtype *ob)
{
    static const byte chances[8] = { 255, 64, 32, 24, 20, 16, 12, 8 };

    if (!AreaByPlayer (ob->areanumber) || !insight (ob))
    {
        ob->hidden = true;
        return;
    }
    ob->hidden = false;

    const int dist = distance (ob);
    if (dist >= BITERANGE && !(ob->temp1 == F_SCHABBS && dist <= 4 * TILEGLOBAL))
    {
        if (ob->temp1 == F_DOG || dist >= 8 * TILEGLOBAL)
            return;
        const int chance = chances[dist >> TILESHIFT] << (gamestate.difficulty >= gd_medium);
        if (US_RndT () >= chance)
            return;
    }
    ob->state = &states[first[ob->temp1].ready];    // the engine goes on to the first state of the attack
    if (SNESGAME)
        B_Chase (ob);                               // the last step comes after the decision there
}

static void shoot (objtype *ob)
{
    int dist, damage;

    if (!AreaByPlayer (ob->areanumber))
        return;
    madenoise = true;
    sound (ob->temp1 >= F_HANS ? BS_BIGGUN : BS_PISTOL, ob);
    if (!insight (ob))
        return;

    dist = distance (ob) >> 8;                  // 256 in a tile
    if (dist >= 16 * 256)
        return;
    if (ob->temp1 == F_OFFICER || ob->temp1 >= F_HANS)
        dist = SDL_max (dist - 256, 0);         // better shots
    if (thrustspeed)
    {
        // harder to hit when moving
        if (dist >= 224 * 16)
            return;
        dist += 32 * 16;
    }
    if (US_RndT () * 16 <= dist)
        return;

    damage = gamestate.difficulty == gd_baby ? (US_RndT () & 3) + 1
        : gamestate.difficulty == gd_easy ? (US_RndT () & 7) + 1 : (US_RndT () & 7) + 3;
    if (Snes_IsBeta ())                         // twice as much as later, but only in half of the distance
        damage <<= dist < 16 * 16 ? 3 : dist < 32 * 16 ? 2 : 0;
    else if (dist < 32 * 16)
        damage <<= 2;
    else if (dist < 64 * 16)
        damage <<= 1;
    TakeDamage (damage, ob);
}

static void bite (objtype *ob)
{
    evenpitch = true;                           // only the bark at the first sight changes
    sound (BS_DOGBARK, ob);
    evenpitch = false;
    if (distance (ob) > BITERANGE)
        return;
    TakeDamage (gamestate.difficulty == gd_baby ? (US_RndT () & 3) + 3
                : gamestate.difficulty == gd_easy ? (Snes_IsBeta () ? (US_RndT () & 15) + 1 : (US_RndT () & 7) + 3) : (US_RndT () & 15) + 4, ob);
}

/*
=============================================================================

                                MISSILES

=============================================================================
*/

static objtype *fire (objtype *from, int state, classtype type, int angle, int32_t ahead)
{
    if (objcount >= MAXACTORS - 1)
        return NULL;
    GetNewActor ();
    newobj->state = &states[state];
    newobj->ticcount = 0;
    newobj->x = from->x + FixedMul (ahead, costable[angle]);
    newobj->y = from->y - FixedMul (ahead, sintable[angle]);
    newobj->tilex = (word) (newobj->x >> TILESHIFT);
    newobj->tiley = (word) (newobj->y >> TILESHIFT);
    newobj->areanumber = from->areanumber;
    newobj->obclass = type;
    newobj->dir = nodir;
    newobj->angle = (short) angle;
    newobj->speed = MISSILESPEED;
    newobj->flags = FL_NEVERMARK;
    newobj->active = ac_allways;
    return newobj;
}

static void fireatplayer (objtype *ob, int state, classtype type)
{
    double angle = atan2 ((double) (ob->y - player->y), (double) (player->x - ob->x));

    if (angle < 0)
        angle += 2 * M_PI;
    sound (BS_ROCKET, ob);
    fire (ob, state, type, (int) (angle / (2 * M_PI) * ANGLES) % ANGLES, 0);
}

static void explode (objtype *ob)
{
    ob->x -= FixedMul (ob->speed, costable[ob->angle]);     // not inside of the wall
    ob->y += FixedMul (ob->speed, sintable[ob->angle]);
    ob->tilex = (word) (ob->x >> TILESHIFT);
    ob->tiley = (word) (ob->y >> TILESHIFT);
    sound (BS_BOOM, ob);
    setstate (ob, ob->state == &states[s_missile] ? s_rocketboom : s_flameboom);
}

// In the full Macintosh game only walls, doors, columns and cages stop a rocket, it flies over the other things.
static bool stopsmissile (int x, int y)
{
    if (!actorat[x][y] || ISPOINTER(actorat[x][y]))
        return false;
    if (!MACFULL || tilemap[x][y])
        return true;
    bool thing = false;
    for (statobj_t *check = &statobjlist[0]; check < laststatobj; check++)
        if (check->shapenum != -1 && check->tilex == x && check->tiley == y)
        {
            if (check->shapenum == B_COLUMN || check->shapenum == B_CAGE)
                return true;
            thing = true;
        }
    return !thing;
}

static void B_Missile (objtype *ob)
{
    const bool own = ob->obclass == rocketobj || ob->obclass == fireobj;

    for (unsigned i = 0; i < tics; i++)
    {
        ob->x += FixedMul (ob->speed, costable[ob->angle]);
        ob->y -= FixedMul (ob->speed, sintable[ob->angle]);
        ob->tilex = (word) (ob->x >> TILESHIFT);
        ob->tiley = (word) (ob->y >> TILESHIFT);

        if (!own && distance (ob) < HITRANGE)
        {
            TakeDamage ((US_RndT () & 0x38) + 8, ob);
            explode (ob);
            return;
        }
        if (own)
        {
            bool stopped = false;

            for (objtype *check = player->next; check; check = check->next)
                if ((check->flags & FL_SHOOTABLE) && abs (check->x - ob->x) < HITRANGE && abs (check->y - ob->y) < HITRANGE)
                {
                    DamageActor (check, ob->obclass != rocketobj ? (US_RndT () & 15) + 1 : Snes_IsBeta () ? (US_RndT () & 7) * 8 + 8 : (US_RndT () & 3) * 16 + 16);
                    stopped |= (check->flags & FL_SHOOTABLE) != 0;      // it goes through the ones that it kills
                }
            if (stopped)
            {
                explode (ob);
                return;
            }
        }
        if (ob->tilex >= MAPSIZE || ob->tiley >= MAPSIZE
            || stopsmissile (ob->tilex, ob->tiley))
        {
            explode (ob);
            return;
        }
        if (MAPSPOT (ob->tilex, ob->tiley, 0) >= AREATILE)
            ob->areanumber = (byte) (MAPSPOT (ob->tilex, ob->tiley, 0) - AREATILE);
    }
}

// The actions belong to the start of a state, the engine calls them at the end of the one before.
static void act (objtype *ob)
{
    switch (entry[ob->state->next])
    {
        case A_STEP:
            sound (BS_MECHSTEP, ob);
        case A_TARGET:
            target (ob);
            break;
        case A_SHOOT:
            shoot (ob);
            break;
        case A_BITE:
            bite (ob);
            break;
        case A_THROW:
            fireatplayer (ob, s_needleb, needleobj);
            break;
        case A_LAUNCH:
            fireatplayer (ob, s_enemymissile, hrocketobj);
            shoot (ob);
            break;
        case A_MORPH:
        {
            objtype *const armor = fire (ob, s_armor, inertobj, 0, 0);

            if (armor)
                armor->speed = 0;
            ob->temp1 = F_HITLER;
            ob->obclass = realhitlerobj;
            ob->speed = speedof (F_HITLER);
            break;
        }
        case A_DRAIN:
            if (distance (ob) <= 350 << 8)
                TakeDamage (15, ob);
            break;
        case A_WIN:
            playstate = ex_victorious;
            break;
        case A_SCREAM:
            if (Snes_IsBeta () && ob->temp1 == F_DOG)
                break;                          // its dogs die in silence
            if (SNESGAME)
                sound (ob->temp1 == F_GUARD ? BS_DIE : ob->temp1 == F_OFFICER ? BS_DIE2 : ob->temp1 == F_DOG ? BS_DOGDIE
                       : ob->temp1 == F_MUTANT ? BS_DIEMUTANT : BS_DIEBOSS, ob);
            else
            {
                // The scream ends the shouts
                if (foes[ob->temp1].scream == BS_DIE)
                {
                    SD_StopBurgerSound (BS_SIGHT);
                    SD_StopBurgerSound (BS_SIGHT2);
                    SD_StopBurgerSound (BS_SIGHT3);
                    SD_StopBurgerSound (BS_SIGHT4);
                }
                sound (foes[ob->temp1].scream + (foes[ob->temp1].scream == BS_DIE ? US_RndT () & 1 : 0), ob);
            }
            break;
        case A_THUD:
            sound (BS_BODYFALL, ob);
            if (ob->temp1 == F_DEATHKNIGHT && deadend ())
                playstate = ex_completed;
            break;
    }
}

static int freestatic (void)
{
    for (statobj_t *spot = &statobjlist[0]; spot < laststatobj; spot++)
        if (spot->shapenum == -1)
            return (int) (spot - statobjlist);
    if (laststatobj == &statobjlist[MAXSTATS])
        return -1;
    return (int) (laststatobj++ - statobjlist);
}

static void placeitem (int shape, int tilex, int tiley, bool bonus)
{
    const int number = freestatic ();

    if (number < 0)
        return;
    statobj_t *const spot = &statobjlist[number];
    spot->shapenum = (short) shape;
    spot->tilex = (byte) tilex;
    spot->tiley = (byte) tiley;
    spot->visspot = &spotvis[tilex][tiley];
    spot->flags = bonus ? FL_BONUS : 0;
    spot->itemnumber = (wl_stat_t) 0;
}

static void kill (objtype *ob)
{
    ob->tilex = (word) (ob->x >> TILESHIFT);
    ob->tiley = (word) (ob->y >> TILESHIFT);
    GivePoints (foes[ob->temp1].points);
    switch (ob->temp1)
    {
        case F_SS:
            placeitem (SNESGAME && (bstate.machinegun || (bstate.chaingun && !Snes_IsBeta ())) ? B_AMMO : B_MACHINEGUN, ob->tilex, ob->tiley, true);
            break;
        case F_OFFICER:
        case F_MUTANT:
        case F_GUARD:
            placeitem (B_AMMO, ob->tilex, ob->tiley, true);
            break;
        case F_HANS:
        case F_SCHABBS:
        case F_TRANS:
        case F_UBER:
            placeitem (B_GOLDKEY, ob->tilex, ob->tiley, true);
            break;
        case F_HITLER:
            if (Snes_IsBeta ())
                placeitem (B_GOLDKEY, ob->tilex, ob->tiley, true);
            break;
        case F_DEATHKNIGHT:
            placeitem (MACFULL ? B_SILVERKEY : B_GOLDKEY, ob->tilex, ob->tiley, true);
            break;
    }
    gamestate.killcount++;
    ob->flags &= ~FL_SHOOTABLE;
    actorat[ob->tilex][ob->tiley] = NULL;
    ob->flags |= FL_NONMARK;
    setstate (ob, first[ob->temp1].death);
}

void Burger_DamageActor (objtype *ob, int damage)
{
    static int32_t lastpain;

    madenoise = true;
    if (ob->obclass == ghostobj)
        return;
    if (!(ob->flags & FL_ATTACKMODE))
    {
        if (gamestate.difficulty < gd_hard || SNESGAME)
            damage <<= 1;
        sighting (ob);
    }
    if (damage >= ob->hitpoints)
    {
        ob->hitpoints = 0;
        kill (ob);
        return;
    }
    ob->hitpoints -= (short) damage;

    int pain = first[ob->temp1].pain;
    if (ob->temp1 == F_MECHAHITLER)
    {
        // At half of the hit points the armor is gone
        if (ob->hitpoints > 250 || ob->hitpoints + damage <= 250)
            pain = 0;
        else
            sound (BS_SHIT, ob);
    }
    if ((ob->temp1 != F_MECHAHITLER || !pain) && (SNESGAME || (int32_t) GetTimeCount () - lastpain >= 30))
    {
        lastpain = GetTimeCount ();
        sound (BS_PAIN, ob);
    }
    if (pain && (SNESGAME || ob->state != &states[pain]))
        setstate (ob, pain);
}

/*
=============================================================================

                                PLAYER

=============================================================================
*/

void Burger_NewGame (void)
{
    memset (&bstate, 0, sizeof(bstate));
    bstate.maxammo = 99;
    bstate.nextweapon = wp_pistol;
    bstate.faceframe = 1;
    gamestate.weapon = gamestate.bestweapon = gamestate.chosenweapon = wp_pistol;
    gamestate.ammo = gamestate.difficulty == gd_baby ? 32 : 16;
    gamestate.nextextra = EXTRALIFE;
}

// The weapons are lost, only the easiest game leaves them
void Burger_Died (void)
{
    gamestate.health = 100;
    if (gamestate.difficulty != gd_baby)
    {
        const int treasure = bstate.treasure;

        Burger_NewGame ();
        bstate.treasure = treasure;
        gamestate.ammo = 16;
        gamestate.keys = 0;
    }
    else if (gamestate.ammo < 32)
        gamestate.ammo = 32;
    gamestate.attackframe = gamestate.attackcount = gamestate.weaponframe = 0;
    bstate.faceframe = 1;
    bstate.facecount = 0;
}

void Burger_TakeDamage (int points, objtype *attacker)
{
    if (godmode || playstate == ex_died || playstate == ex_victorious)
        return;

    if (gamestate.health <= points)
    {
        gamestate.health = 0;
        playstate = ex_died;
        killerobj = attacker;
    }
    else
    {
        sound (SNESGAME ? BS_OUCH : BS_OUCH + (US_RndT () & 1), NULL);
        gamestate.health -= (short) points;
    }

    // The face looks at the attacker
    double angle = atan2 ((double) (player->y - attacker->y), (double) (attacker->x - player->x)) * 180 / M_PI - player->angle;
    while (angle > 180)
        angle -= 360;
    while (angle < -180)
        angle += 360;
    bstate.faceframe = angle > 0 ? (angle > 45 ? 3 : 1) : (angle < -45 ? 2 : 0);
    if (gamestate.health <= BEATENUP)
        bstate.faceframe += 5;
    bstate.facecount = Snes_IsBeta () ? 30 * 4 : SNESGAME ? 90 * 4 : 120;
    Burger_DrawStatus ();
}

static void heal (int points)
{
    gamestate.health = (short) SDL_min (gamestate.health + points, 100);
    if (Snes_IsBeta ())
        return;                                 // the face changes later
    bstate.faceframe = gamestate.health <= BEATENUP ? 5 : 0;
}

static void giveammo (int count)
{
    const bool none = gamestate.ammo == 0;

    gamestate.ammo = (short) SDL_min (gamestate.ammo + count, bstate.maxammo);
    if ((none || SNESGAME) && gamestate.weapon == wp_knife)
        bstate.nextweapon = bstate.chaingun ? wp_chaingun : bstate.machinegun ? wp_machinegun : wp_pistol;
}

static void givegas (int count)
{
    bstate.gas = SDL_min (bstate.gas + count, 99);
    if (SNESGAME && gamestate.weapon == wp_knife && bstate.flamethrower)
        bstate.nextweapon = wp_flamethrower;
}

static int maxmissiles (void)
{
    return Snes_IsBeta () ? 9 : 99;
}

static void givemissiles (int count)
{
    bstate.missiles = SDL_min (bstate.missiles + count, maxmissiles ());
    if (SNESGAME && gamestate.weapon == wp_knife && bstate.launcher)
        bstate.nextweapon = wp_launcher;
}

// The Super Nintendo gives six bullets with every weapon, also with those that do not need them.
static void giveweapon (int *owned, int weapon)
{
    if (SNESGAME)
    {
        *owned = true;
        giveammo (6);
    }
    if ((!*owned || SNESGAME) && bstate.nextweapon < weapon)
        bstate.nextweapon = weapon;
    *owned = true;
}

static void extralife (void)
{
    if (gamestate.lives < (Snes_IsBeta () ? 8 : 9))
        gamestate.lives++;
    sound (BS_EXTRA, NULL);
}

void Burger_GivePoints (int points)
{
    gamestate.score += points;
    while (gamestate.score >= gamestate.nextextra)
    {
        gamestate.nextextra += EXTRALIFE;
        extralife ();
    }
}

static void happy (void)
{
    sound (BS_THUMBSUP, NULL);
    if (Snes_IsBeta ())
        return;                                 // BJ does not smile yet
    bstate.faceframe = 4;
    bstate.facecount = SNESGAME ? 32 * 4 : 120;
}

// Everything in a tile that the player touches is taken.
void Burger_TouchTile (int x, int y)
{
    for (statobj_t *check = &statobjlist[0]; check < laststatobj; check++)
        if (check->shapenum != -1 && (check->flags & FL_BONUS) && check->tilex == x && check->tiley == y)
            GetBonus (check);
}

// What keeps a door open: 0 = nothing, 1 = an item or someone, 2 = a body, for good
int Burger_InDoor (int x, int y)
{
    int found = actorat[x][y] != NULL;

    for (objtype *ob = player->next; ob; ob = ob->next)
        if (ob->x >> TILESHIFT == x && ob->y >> TILESHIFT == y && ob->hitpoints <= 0 && !(ob->flags & FL_SHOOTABLE)
            && ob->temp1 >= 0 && ob->temp1 < NUMFOES && ob->obclass == foes[ob->temp1].obclass)
            return 2;
    for (statobj_t *check = &statobjlist[0]; check < laststatobj; check++)
        if (check->shapenum != -1 && (check->flags & FL_BONUS) && check->tilex == x && check->tiley == y)
            found = 1;
    return found;
}

// The same for a door that closes, it is in the list itself
bool Burger_InThisTile (int x, int y)
{
    for (objtype *ob = player->next; ob; ob = ob->next)
        if (ob->x >> TILESHIFT == x && ob->y >> TILESHIFT == y && ob->obclass != inertobj && ob->obclass != ghostobj
            && ob->temp1 >= 0 && ob->temp1 < NUMFOES && ob->obclass == foes[ob->temp1].obclass)
            return true;
    for (statobj_t *check = &statobjlist[0]; check < laststatobj; check++)
        if (check->shapenum != -1 && (check->flags & FL_BONUS) && check->tilex == x && check->tiley == y)
            return true;
    return false;
}

void Burger_GetBonus (statobj_t *check)
{
    // With the cheat for god mode everything can be taken on the Macintosh
    const bool always = MACGAME && godmode;
    const bool beta = Snes_IsBeta ();
    const bool healthy = !always && gamestate.health == 100, full = !always && gamestate.ammo == bstate.maxammo;

    switch (check->shapenum)
    {
        case B_HEALTH:
        case B_FOOD:
        case B_DOGFOOD:
            if (healthy)
                return;
            sound (check->shapenum != B_DOGFOOD ? BS_HEAL : SNESGAME ? BS_BONUS : BS_DOGBARK, NULL);
            heal (check->shapenum == B_HEALTH ? 25 : check->shapenum == B_FOOD ? 10 : 4);
            break;
        case B_GOLDKEY:
        case B_SILVERKEY:
            gamestate.keys |= 1 << (check->shapenum - B_GOLDKEY);
            sound (BS_GETKEY, NULL);
            break;
        case B_CROSS:
        case B_CHALICE:
        case B_CHEST:
        case B_CROWN:
            sound (BS_BONUS, NULL);
            gamestate.treasurecount++;
            // In the beta a chalice counts twice, a chest three times and a crown four times
            bstate.treasure += beta ? check->shapenum - B_CROSS + 1 : 1;
            if (bstate.treasure >= 50)
            {
                bstate.treasure -= 50;
                extralife ();
            }
            break;
        case B_AMMO:
        case B_AMMOCASE:
            if (full)
                return;
            sound (BS_GETAMMO, NULL);
            giveammo (check->shapenum == B_AMMO ? 5 : 25);
            break;
        case B_MISSILES:
            if (bstate.missiles == maxmissiles () && !always)
                return;
            sound (BS_GETAMMO, NULL);
            givemissiles (beta ? 3 : 5);
            break;
        case B_GASCAN:
            if (bstate.gas == 99 && !always)
                return;
            sound (BS_GETAMMO, NULL);
            givegas (beta ? 10 : 14);
            break;
        case B_MACHINEGUN:
            if (bstate.machinegun && full && !SNESGAME)
                return;
            if (!SNESGAME)
                giveammo (6);
            giveweapon (&bstate.machinegun, wp_machinegun);
            sound (SNESGAME ? BS_THUMBSUP : BS_GETAMMO, NULL);
            break;
        case B_CHAINGUN:
            if (!SNESGAME)
                giveammo (20);
            giveweapon (&bstate.chaingun, wp_chaingun);
            happy ();
            break;
        case B_FLAMETHROWER:
            giveweapon (&bstate.flamethrower, wp_flamethrower);
            givegas (beta ? 10 : 20);
            happy ();
            break;
        case B_LAUNCHER:
            giveweapon (&bstate.launcher, wp_launcher);
            givemissiles (beta ? 3 : 5);
            happy ();
            break;
        case B_ONEUP:
            heal (99);
            if (beta)
                giveammo (25);
            extralife ();
            gamestate.treasurecount++;
            break;
        case B_BACKPACK:
            // Only room for more on the Super Nintendo, nothing is in it
            if (bstate.maxammo >= 299 && SNESGAME)
                return;
            if (bstate.maxammo < 299)
                bstate.maxammo += 100;
            sound (BS_GETAMMO, NULL);
            if (!SNESGAME)
            {
                giveammo (20);
                givegas (2);
                givemissiles (5);
            }
            break;
        default:
            return;
    }
    check->shapenum = -1;
    Burger_DrawStatus ();
}

static int *ammoof (int weapon)
{
    static int none;

    none = 1;
    return weapon == wp_flamethrower ? &bstate.gas : weapon == wp_launcher ? &bstate.missiles : &none;
}

static bool loaded (int weapon)
{
    return weapon == wp_knife || (weapon <= wp_chaingun ? gamestate.ammo > 0 : *ammoof (weapon) > 0);
}

static bool owned (int weapon)
{
    switch (weapon)
    {
        case wp_machinegun:
            return bstate.machinegun != 0;
        case wp_chaingun:
            return bstate.chaingun != 0;
        case wp_flamethrower:
            return bstate.flamethrower != 0;
        case wp_launcher:
            return bstate.launcher != 0;
        default:
            return true;
    }
}

// A better gun takes the place of the weaker ones when the weapon is changed on the Super Nintendo.
static bool usable (int weapon)
{
    if (!owned (weapon) || !loaded (weapon))
        return false;
    return !SNESGAME || !((weapon == wp_pistol && (bstate.machinegun || bstate.chaingun))
                          || (weapon == wp_machinegun && bstate.chaingun));
}

static void outofammo (void)
{
    if (SNESGAME)
    {
        // The next one that works, the knife only if there is nothing else
        for (int i = 1; i <= NUMBWEAPONS; i++)
        {
            const int next = (bstate.nextweapon + i) % NUMBWEAPONS;

            if (next != wp_knife && usable (next))
            {
                bstate.nextweapon = next;
                return;
            }
        }
        bstate.nextweapon = wp_knife;
        return;
    }

    static const int order[] = { wp_launcher, wp_flamethrower, wp_chaingun, wp_machinegun, wp_pistol, wp_knife };

    for (size_t i = 0; i < lengthof(order); i++)
        if (owned (order[i]) && loaded (order[i]))
        {
            bstate.nextweapon = order[i];
            return;
        }
}

// Select on the console only goes to the knife without any ammo
static bool knifeonly (void)
{
    for (int i = wp_pistol; i < NUMBWEAPONS; i++)
        if (usable (i))
            return false;
    return true;
}

static void changeweapon (void)
{
    int wanted = -1;

    if ((buttonstate[bt_nextweapon] && !buttonheld[bt_nextweapon]) || (buttonstate[bt_prevweapon] && !buttonheld[bt_prevweapon]))
    {
        const int step = buttonstate[bt_nextweapon] ? 1 : NUMBWEAPONS - 1;

        wanted = bstate.nextweapon;
        do
            wanted = (wanted + step) % NUMBWEAPONS;
        while (!usable (wanted) || (demoplayback && wanted == wp_knife && !knifeonly ()));
    }
    for (int i = wp_knife; i <= wp_chaingun; i++)
        if (buttonstate[bt_readyknife + i - wp_knife])
            wanted = i;
    if (Keyboard[sc_5] && !Controls_KeyUsed (sc_5))
        wanted = wp_flamethrower;
    if (Keyboard[sc_6] && !Controls_KeyUsed (sc_6))
        wanted = wp_launcher;
    if (wanted >= 0 && owned (wanted) && loaded (wanted))
        bstate.nextweapon = wanted;
}

// How far the wall in the middle of the view is away, 256 is one tile
static int walldistance (double turn)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    const double across = cos (turn) * 4, down = -sin (turn) * 4;
    double x = player->x / 256.0, y = player->y / 256.0;

    for (int gone = 0; gone < 32 * 256; gone += 4, x += across, y += down)
    {
        const int tilex = (int) x >> 8, tiley = (int) y >> 8;
        if (x < 0 || y < 0 || tilex >= MAPSIZE || tiley >= MAPSIZE)
            break;
        const int tile = tilemap[tilex][tiley];

        if (tile & 0x80)
        {
            // Doors stand in the middle of the tile
            const doorobj_t &door = doorobjlist[tile & 0x7f];
            const double before = (door.vertical ? x : y) - 128, after = before + (door.vertical ? across : down);
            const int middle = (door.vertical ? tilex : tiley) << 8;

            if ((before < middle) != (after < middle)
                && (int) (door.vertical ? y : x) % 256 >= doorposition[tile & 0x7f] >> 8)
                return gone;
        }
        else if (tile == 64 && pwallstate)
        {
            const double left = x - (pwallx * 256 + dx[pwalldir] * pwallpos * 4);
            const double top = y - (pwally * 256 + dy[pwalldir] * pwallpos * 4);

            if (left >= 0 && left < 256 && top >= 0 && top < 256)
                return gone;
        }
        else if (tile)
            return gone;
    }
    return 32 * 256 - 1;
}

// The console finds the target in the picture that is on the screen when the shot starts. The picture has 112
// columns and an enemy counts when a part of it is not more than eight from the middle.
static struct { objtype *ob; int scale; } targets[MAXACTORS];
static int numtargets;

void Snes_FindTargets (void)
{
    const double turn = (player->angle - anglefrac / 20.0) * M_PI / 180;
    const double seen = demoplayback ? turn + M_PI / 128 : turn;            // its table is half a step off
    const int sine = (int) (256 * sin (seen)), cosine = (int) (256 * cos (seen));
    const int projection = 56 * 0x8000 / 0xa0;
    const auto scaleof = [projection] (int distance) { return SDL_min (projection * 256 / SDL_max (distance, 1), 0xffff); };
    const int wall = scaleof (walldistance (turn));

    numtargets = 0;
    for (objtype *ob = player->next; ob; ob = ob->next)
    {
        if (!(ob->flags & FL_SHOOTABLE))
            continue;

        const int x = (ob->x >> 8) - (player->x >> 8), y = (player->y >> 8) - (ob->y >> 8);
        const int ahead = SDL_min ((x * cosine >> 8) + (y * sine >> 8), 32 * 256 - 1);
        const int side = -((y * cosine >> 8) - (x * sine >> 8));
        // The size is that of a place a quarter of a tile closer, so nobody stands with an arm in the wall
        const int scale = scaleof (SDL_max (ahead - 64, 62));

        if (ahead < 0 || abs (side) > ahead + ahead / 2 || wall > scale)
            continue;

        const int width = bdata.sprites[ob->state->shapenum].width * scale >> 13;
        const int left = 56 + (side * (scaleof (ahead) * 2 & 0xffff) >> 16) - (width >> 1);
        if (!width || left > 56 + 8 || left + width - 1 < 56 - 8)
            continue;

        int place = numtargets++;
        for (; place > 0 && targets[place - 1].scale >> 6 <= scale >> 6; place--)
            targets[place] = targets[place - 1];
        targets[place].ob = ob;
        targets[place].scale = scale;
    }
}

// The closest enemy in the middle of the view that is not behind a wall
static objtype *aim (void)
{
    objtype *closest = NULL;

    if (SNESGAME)
    {
        for (int i = 0; i < numtargets; i++)
            if (targets[i].ob->flags & FL_SHOOTABLE)
                return targets[i].ob;
        return NULL;
    }
    for (objtype *check = player->next; check; check = check->next)
    {
        if (!(check->flags & FL_SHOOTABLE) || !(check->flags & FL_VISABLE) || check->viewheight == 0)
            continue;
        const bpicture_t &sprite = bdata.sprites[check->state->shapenum];
        const int half = (check->viewheight >> 3) * SDL_max (sprite.width, 1) / bdata.spritesize;
        const int slack = SDL_max (viewwidth * 8 / 320, 1);

        if ((int) (short) check->viewx - half > centerx + slack || (int) (short) check->viewx + half < centerx - slack)
            continue;
        if ((closest == NULL || check->transx < closest->transx) && check->viewheight >= wallheight[centerx])
            closest = check;
    }
    return closest;
}

static void knife (void)
{
    objtype *const ob = aim ();

    if (ob && distance (ob) <= KNIFERANGE)
    {
        DamageActor (ob, US_RndT () & (SNESGAME ? 3 : 15));
        sound (BS_KNIFE, NULL);
    }
    else
        sound (BS_KNIFEMISS, NULL);
}

static void attack (void)
{
    switch (gamestate.weapon)
    {
        case wp_knife:
            knife ();
            return;
        case wp_flamethrower:
        case wp_launcher:
            madenoise |= gamestate.weapon == wp_launcher || !SNESGAME;
            sound (gamestate.weapon == wp_launcher ? BS_ROCKET : BS_FLAME, NULL);
            IN_Rumble (90, 90, 160);
            if (!ammocheat && !(godmode && MACGAME))         // the cartridge still counts them
                --*ammoof (gamestate.weapon);
            fire (player, gamestate.weapon == wp_launcher ? s_missile : s_flame,
                  gamestate.weapon == wp_launcher ? rocketobj : fireobj, player->angle,
                  !SNESGAME ? TILEGLOBAL / 4 : Snes_IsBeta () ? 191 * 64 : TILEGLOBAL / 4 + (gamestate.weapon == wp_flamethrower ? 191 * 64 : 0));
            break;
        default:
            sound (gamestate.weapon == wp_chaingun ? BS_CHAINGUN : gamestate.weapon == wp_machinegun ? BS_MACHINEGUN : BS_PISTOL, NULL);
            IN_Rumble (60, 75, 130);
            madenoise = true;
            if (!ammocheat && !(godmode && MACGAME))         // the cartridge still counts them
                gamestate.ammo--;
            if (objtype *const ob = aim ())
                DamageActor (ob, distance (ob) < 2 * TILEGLOBAL ? US_RndT () & 15 : US_RndT () & 7);
            break;
    }
    Burger_DrawStatus ();
}

// One step of the weapon: 1 = up, 2 and 3 = shots, 4 = back or again, 5 = done
static void nextframe (void)
{
    const int weapon = gamestate.weapon;

    switch (++gamestate.attackframe)
    {
        case 2:
            if (loaded (weapon))
                attack ();
            else
                gamestate.attackframe = 4;
            break;
        case 3:
            if (weapon == wp_chaingun || weapon == wp_flamethrower)
            {
                if (loaded (weapon))
                    attack ();
                else
                    gamestate.attackframe++;
            }
            break;
        case 4:
            if (buttonstate[bt_attack] && loaded (weapon)
                && (weapon == wp_machinegun || weapon == wp_chaingun || weapon == wp_flamethrower))
            {
                gamestate.attackframe = 2;
                attack ();
            }
            break;
        case 5:
            if (!loaded (weapon))
                outofammo ();
            gamestate.attackframe = gamestate.attackcount = 0;
            break;
    }
}

/*
=============================================================================

                      THE DEMOS OF THE SUPER NINTENDO

They are in the cartridge behind the title picture. Every step of 1/15 of a second has three bytes: the angle, the
movement of the SNES Mouse and the buttons. The game has to do exactly the same as the console, or the player runs
into walls, so the numbers have the same few bits here.

=============================================================================
*/

static const byte *demo;
static int demoangle, demomouse;
void ClipMove (objtype *ob, int32_t xmove, int32_t ymove);

// Called instead of the controls, returns false at the end
bool Snes_ReadDemo (void)
{
    const int buttons = demo[2];

    demoangle = demo[0] >> 1;
    // The beta plays every movement of the mouse as one to the back, so the player strays around
    demomouse = Snes_IsBeta () ? demo[1] : (Sint8) demo[1];
    demo += 3;
    buttonstate[bt_attack] = buttons & 1;
    buttonstate[bt_use] = (buttons & 2) != 0;
    buttonstate[bt_run] = (buttons & 4) != 0;
    buttonstate[bt_strafeleft] = (buttons & 8) != 0;
    buttonstate[bt_straferight] = (buttons & 16) != 0;
    buttonstate[bt_nextweapon] = (buttons & 32) != 0;
    buttonstate[bt_moveforward] = (buttons & 64) != 0;
    return !(buttons & 128);
}

// Sine and cosine of the console: 128 angles, 1/256
static int demothrust (int angle, int speed, bool sine)
{
    const double turn = ((angle & 127) + 0.5) * M_PI / 64;
    const int value = (int) (256 * (sine ? sin (turn) : cos (turn)));

    return (value < 0 ? -1 : 1) * (SDL_min (speed, 255) * abs (value) >> 8);
}

static void demomove (objtype *ob)
{
    const int pace = buttonstate[bt_run] ? 130 : 100;
    const struct { int angle, speed; } moves[] =
    {
        { demoangle - 32, buttonstate[bt_straferight] ? pace / 2 : 0 },
        { demoangle + 32, buttonstate[bt_strafeleft] ? pace / 2 : 0 },
        { demoangle, (buttonstate[bt_moveforward] ? pace : 0) + SDL_max (-demomouse, 0) * 8 },
        { demoangle + 64, SDL_max (demomouse, 0) * 8 }
    };
    int x = 0, y = 0;

    for (size_t i = 0; i < lengthof(moves); i++)
        if (moves[i].speed)
        {
            x += demothrust (moves[i].angle, moves[i].speed, false);
            y -= demothrust (moves[i].angle, moves[i].speed, true);
        }

    const double degrees = demoangle * 360.0 / 128;
    ob->angle = (short) ceil (degrees);
    anglefrac = (short) lround ((ob->angle - degrees) * 20);                  // see ANGLESCALE in wl_agent.cpp
    ob->angle %= ANGLES;

    thrustspeed = abs (x) + abs (y);
    if (thrustspeed)
        ClipMove (ob, x << 8, y << 8);
    ob->tilex = (short) (ob->x >> TILESHIFT);
    ob->tiley = (short) (ob->y >> TILESHIFT);
    ob->areanumber = (byte) (*(mapsegs[0] + (ob->tiley << mapshift) + ob->tilex) - AREATILE);
}

void Snes_PlayDemo (int number)
{
    const boolean god = godmode, ammo = ammocheat;

    demo = Snes_DemoData (number);
    if (!demo)
        return;
    NewGame (gd_easy, 0);
    gamestate.mapon = *demo++;
    godmode = ammocheat = false;
    US_InitRndT (false);

    VW_FadeOut ();
    DrawPlayScreen ();
    startgame = false;
    demoplayback = true;
    SetupGameLevel ();
    StartMusic ();
    PlayLoop ();
    demoplayback = false;
    StopMusic ();
    VW_FadeOut ();
    godmode = god;
    ammocheat = ammo;
}

void Burger_PlayerThink (objtype *ob)
{
    if (!SNESGAME)
        Burger_UpdateFace ();                   // comes after the enemies there, see PlayLoop
    changeweapon ();

    const int32_t oldx = ob->x, oldy = ob->y;
    if (demoplayback)
        demomove (ob);
    else
        ControlMovement (ob);
    if (buttonstate[bt_use])
        Cmd_Use ();
    if (ob->x == oldx && ob->y == oldy)
        thrustspeed = 0;                        // running into a wall is not moving

    if (buttonstate[bt_attack])
    {
        if (!bstate.attackheld && !gamestate.attackframe)
        {
            bstate.attackheld = true;
            if (!loaded (gamestate.weapon))
                outofammo ();
            gamestate.attackframe = 1;
            gamestate.attackcount = SHOTTICS;
        }
    }
    else
        bstate.attackheld = false;

    if (!gamestate.attackframe)
    {
        if (gamestate.weapon != bstate.nextweapon)
        {
            gamestate.weapon = gamestate.chosenweapon = (weapontype) bstate.nextweapon;
            Burger_DrawStatus ();
        }
        return;
    }
    gamestate.attackcount -= (short) tics;
    while (gamestate.attackframe && gamestate.attackcount <= 0)
    {
        gamestate.attackcount += SHOTTICS;
        nextframe ();
    }
}

// Words that are typed during the game of the Macintosh, from Rebecca Heineman's source code. Returns true if
// one of them was finished.
bool macshowpush;

bool Mac_CheckCheats (void)
{
    static const char *const words[] = { "XUSCNIELPPA", "IDDQD", "BURGER", "WOWZERS", "LEDOUX", "SEGER", "MCCALL", "APPLEIIGS" };
    enum { W_ALL, W_GOD, W_WEAPONS, W_AMMO, W_ALL2, W_KEYS, W_LEVEL, W_PUSH };
    static size_t word, count;
    bool finished = false;

    for (char letter = IN_TypedLetter (); letter; letter = IN_TypedLetter ())
    {
        if (count == 0 || words[word][count] != letter)
        {
            // A wrong letter can be the first one of another word
            count = 0;
            for (size_t i = 0; i < lengthof(words) && count == 0; i++)
                if (words[i][0] == letter)
                    word = i, count = 1;
            continue;
        }
        if (words[word][++count])
            continue;

        bool on = true;
        count = 0;
        finished = true;
        switch (word)
        {
            case W_ALL:
            case W_ALL2:
                // Typed again it ends in the full game
                if (MACFULL && godmode)
                {
                    godmode = on = false;
                    break;
                }
                gamestate.keys |= 3;
                godmode = true;
                // fall through
            case W_WEAPONS:
                bstate.machinegun = bstate.chaingun = bstate.flamethrower = bstate.launcher = true;
                giveammo (bstate.maxammo);
                givegas (99);
                givemissiles (99);
                break;
            case W_GOD:
                godmode ^= 1;
                on = godmode || !MACFULL;
                break;
            case W_AMMO:
                bstate.maxammo = 999;
                giveammo (999);
                break;
            case W_KEYS:
                gamestate.keys |= 3;
                break;
            case W_LEVEL:
                gamestate.mapon++;
                if (gamestate.mapon >= (int) bdata.episodes[gamestate.episode].maps.size ())
                    gamestate.mapon = 0;
                playstate = ex_warped;
                break;
            case W_PUSH:
                macshowpush = !macshowpush;
                on = macshowpush || !MACFULL;
                break;
        }
        sound (on ? BS_BONUS : BS_MENU, NULL);
        Burger_DrawStatus ();
    }
    return finished;
}

// Buttons that are pressed while the map of the Super Nintendo is open. The numbers are from the cartridge.
// In the beta one bit for every button, B is 1 and A is 0
bool Snes_BetaMapCode (int code)
{
    switch (code)
    {
        case 0x80:                      // B, 7 x A
            Snes_MapCode (0x1b);
            return true;
        case 0xc0:                      // 2 x B, 6 x A
            Snes_MapCode (0x62);
            return true;
        case 0xe0:                      // 3 x B, 5 x A
            Snes_MapCode (0x9b);
            return true;
    }
    return false;
}

bool Snes_MapCode (int code)
{
    switch (code)
    {
        case 0x1b:                      // R, Up, B, A
            bstate.machinegun = bstate.chaingun = bstate.flamethrower = bstate.launcher = true;
            gamestate.ammo = bstate.maxammo = 299;
            bstate.gas = 99;
            bstate.missiles = 9;
            gamestate.health = 100;
            gamestate.keys = 3;
            Notice ("All weapons and keys", true);
            break;
        case 0x62:                      // Up, B, R, B
            playstate = ex_completed;
            break;
        case 0x9b:                      // B, Up, B, A
            godmode ^= 1;
            Notice (godmode ? "God mode on" : "God mode off", true);
            break;
        case 0xf6:                      // A, A, Up, B
            Map_ShowAll ();
            Notice ("Whole map", true);
            break;
        default:
            return false;
    }
    return true;
}

/*
=============================================================================

                                LEVELS

=============================================================================
*/

static bmap_t map;
static byte exits[64][64];              // 1 = to the next level, 2 = to the secret one

bool Burger_LevelExists (int level)
{
    const int episode = level / BLEVELS, number = level % BLEVELS;

    return level >= 0 && episode < (int) bdata.episodes.size () && number < (int) bdata.episodes[episode].maps.size ();
}

// Makes the two planes of the PC: walls, doors and rooms, and the pushwalls
// Floor 5-6 of the Super Nintendo beta has no way out and no boss, although the briefing tells of the Death Knight.
static bool deadend (void)
{
    const bmapinfo_t &map = bdata.episodes[gamestate.episode].maps[gamestate.mapon];

    return SNESGAME && map.scenario == 5 && map.floor == 6 && !memchr (exits, 1, sizeof(exits));
}

static bool solid (int x, int y)
{
    return x < 0 || y < 0 || x > 63 || y > 63 || (map.tiles[y][x] & 0x80);
}

// The golden door on floor 1-3 of the Macintosh is marked as turned the wrong way. It was still drawn right, as the
// Macintosh has a list of all the walls it draws, but it made no sound: the walls beside it were taken for the rooms.
static int doorway (int x, int y, int type)
{
    const bool besides = solid (x - 1, y) && solid (x + 1, y), behind = solid (x, y - 1) && solid (x, y + 1);
    const bool openx = !solid (x - 1, y) && !solid (x + 1, y), openy = !solid (x, y - 1) && !solid (x, y + 1);

    if (type & 1 ? behind && openx : besides && openy)
        return type ^ 1;
    return type;
}

void Burger_CacheMap (int level)
{
    const int episode = level / BLEVELS, number = level % BLEVELS;

    if (!Burger_LevelExists (level) || !(MACGAME ? Mac_LoadMap (episode, number, &map) : Snes_LoadMap (episode, number, &map)))
        Quit ("Level %d is missing.", number + 1);

    memset (exits, 0, sizeof(exits));
    memset (sightblocked, 0, sizeof(sightblocked));
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++)
        {
            const byte tile = map.tiles[y][x];

            mapsegs[0][y * 64 + x] = tile & 0x80 ? ((tile - 1) & 0x1f) + 1 : AREATILE + (map.soundareas[tile & 63] & 63);
            mapsegs[1][y * 64 + x] = 0;
        }

    const byte *entry = map.spawns.empty () ? NULL : &map.spawns[0];
    const byte *const end = entry + map.spawns.size ();
    for (int i = 0; i < map.numspawns && entry + 3 <= end; i++, entry += 3)
    {
        const int x = entry[0] & 63, y = entry[1] & 63, type = entry[2], place = y * 64 + x;

        if (type >= 90 && type < 98)
            mapsegs[0][place] = (word) (doorway (x, y, type) + (type >= 96 ? 4 : 0));     // the elevators have other numbers
        else if (type == 98)
        {
            if (entry + 4 > end)
                break;
            mapsegs[0][place] = SDL_max (entry[3] & 0x3f, 1);
            mapsegs[1][place] = 98;
            entry++;
        }
        else if (type == 100 || type == 101)
            exits[x][y] = (byte) (type - 99);
        else if (type >= 19 && type <= 22)
            mapsegs[1][place] = (word) type;
    }
}

int Burger_Exit (int x, int y)
{
    return exits[x & 63][y & 63];
}

static void spawnfoe (int type, int x, int y, bool ambush)
{
    if (objcount >= MAXACTORS - 1)
        return;
    if (type >= F_GHOST && type < F_GHOST + 4)
    {
        SpawnNewObj (x, y, &states[s_ghosts + type - F_GHOST]);
        newobj->obclass = ghostobj;
        newobj->speed = MACGAME ? SPEED (7) : SPDDOG;
        newobj->dir = east;
        newobj->flags |= FL_AMBUSH;
        if (!loadedgame && !MACGAME)            // the Macintosh does not count them
        {
            gamestate.killtotal++;
            gamestate.killcount++;
        }
        return;
    }
    if (type >= NUMFOES)
        return;
    SpawnNewObj (x, y, &states[first[type].stand]);
    newobj->obclass = foes[type].obclass;
    newobj->temp1 = (short) type;
    newobj->temp2 = 0;
    newobj->hitpoints = (short) hitpointsof (type);
    newobj->speed = speedof (type);
    newobj->dir = nodir;
    newobj->flags |= FL_SHOOTABLE | (ambush ? FL_AMBUSH : 0);
    if (!loadedgame)
        gamestate.killtotal++;
}

void Burger_SpawnThings (void)
{
    // What stands in the way, in the order of the items: # solid, + can be taken
    static const char kinds[] = ".###.+#####...##++++++++++++++##++++";
    const byte *entry = map.spawns.empty () ? NULL : &map.spawns[0];
    const byte *const end = entry + map.spawns.size ();

    for (int i = 0; i < map.numspawns && entry + 3 <= end; i++, entry += 3)
    {
        const int x = entry[0] & 63, y = entry[1] & 63, type = entry[2];

        if (type >= 19 && type <= 22)
            SpawnPlayer (x, y, type - 19);
        else if (type >= 23 && type < 59)
        {
            const char kind = kinds[type - 23];

            placeitem (B_PUDDLE + type - 23, x, y, kind == '+');
            if (kind == '#')
                actorat[x][y] = (objtype *) 64;
            if (type - 23 + B_PUDDLE >= B_CROSS && type - 23 + B_PUDDLE <= B_ONEUP && !loadedgame)
                gamestate.treasuretotal++;
        }
        else if (type == 59 && MACFULL)
            placeitem (B_GUARD + 10, x, y, false);              // a dead guard
        else if (type == 98)
        {
            if (!loadedgame)
                gamestate.secrettotal++;
            entry++;
        }
        else if (type >= 108 && type < 126)
            spawnfoe (type - 108, x, y, false);
        else if (type >= 126 && type < 140)
            spawnfoe (type - 126, x, y, true);
    }

    // He waits at the same place in the finished game.
    if (deadend ())
        spawnfoe (F_DEATHKNIGHT, 19, 21, false);
}

static const bmapinfo_t &info (void)
{
    return bdata.episodes[gamestate.episode].maps[gamestate.mapon];
}

int Burger_LevelAfter (void)
{
    return playstate == ex_secretlevel ? info ().secret : info ().next;
}

bool Burger_LastLevel (void)
{
    return Burger_LevelAfter () < 0 || Burger_LevelAfter () >= (int) bdata.episodes[gamestate.episode].maps.size ();
}

void Burger_NextLevel (void)
{
    gamestate.mapon = (short) Burger_LevelAfter ();
}

// The sounds that the rest of the port asks for
int Burger_PcSound (int sound)
{
    static const struct { int pc, burger; } sounds[] =
    {
        { OPENDOORSND, BS_DOOR }, { CLOSEDOORSND, BS_DOOR }, { NOWAYSND, BS_LOCKED }, { PUSHWALLSND, BS_PUSHWALL },
        { DONOTHINGSND, BS_HITWALL }, { PLAYERDEATHSND, BS_PLAYERDIE }, { MOVEGUN1SND, BS_MENU }, { MOVEGUN2SND, BS_MENU },
        { SHOOTSND, BS_OK }, { ESCPRESSEDSND, BS_OK }
    };

    if (sound >= BURGERSOUND)
        return sound - BURGERSOUND;
    for (size_t i = 0; i < lengthof(sounds); i++)
        if (sounds[i].pc == sound)
            return sounds[i].burger;
    return -1;
}

int Burger_Song (void)
{
    const std::vector<int> &songs = bdata.episodes[gamestate.episode].songs;

    return gamestate.mapon + 2 < (int) songs.size () ? songs[gamestate.mapon + 2] : 0;
}

int Burger_MenuSong (bool intermission)
{
    const std::vector<int> &songs = bdata.episodes[0].songs;

    return songs.size () > 1 ? songs[intermission] : 0;
}

/*
=============================================================================

                                SETUP

=============================================================================
*/

void Burger_Save (FILE *file)
{
    if (BURGER)
        fwrite (&bstate, sizeof(bstate), 1, file);
    if (SNESGAME)
        Snes_SavePassword (file);
    if (BURGER)
        fwrite (sightblocked, sizeof(sightblocked), 1, file);
    if (SNESGAME)
        fwrite (&snestotaltime, sizeof(snestotaltime), 1, file);
}

void Burger_Load (FILE *file)
{
    bstate_t old;

    if (!BURGER)
        return;
    if (fread (&old, sizeof(old), 1, file) == 1 && old.maxammo >= 99 && old.maxammo <= 999 && old.nextweapon >= wp_knife
        && old.nextweapon < NUMBWEAPONS && old.faceframe >= 0 && old.faceframe < 10)
        bstate = old;
    else
        Burger_NewGame ();
    if (SNESGAME)
        Snes_LoadPassword (file);
    if (fread (sightblocked, sizeof(sightblocked), 1, file) != 1)
        memset (sightblocked, 0, sizeof(sightblocked));         // from an older version
    if (SNESGAME && (fread (&snestotaltime, sizeof(snestotaltime), 1, file) != 1 || snestotaltime < 0))
        snestotaltime = 0;
}

int Burger_WalkShape (int foe, int frame, int *tics)
{
    // In the order of the show at the end of the game
    static const byte order[NUMFOES] = { F_GUARD, F_OFFICER, F_SS, F_MUTANT, F_DOG, F_HANS, F_SCHABBS, F_TRANS, F_UBER, F_DEATHKNIGHT,
                                         F_MECHAHITLER, F_HITLER };
    const foe_t &data = foes[order[foe]];

    *tics = data.walktics[frame & 3];
    return data.sprite + data.walks + (frame & 3);
}

// Looks through the folders of the other versions
const char *Burger_Find (const char *wanted)
{
    for (int i = 0; i < numdatadirs; i++)
    {
        // The games next to this one have folders of their own.
        const size_t length = strlen (datadirs[i]);
        if (length > 2 && !strcmp (datadirs[i] + length - 2, ".."))
            continue;
        if ((wanted == NULL || !strcmp (wanted, "mac")) && Mac_Find (datadirs[i]))
        {
            datadir = datadirs[i];
            return "mac";
        }
        if ((wanted == NULL || !strcmp (wanted, "snes")) && Snes_Find (datadirs[i]))
        {
            datadir = datadirs[i];
            return "snes";
        }
    }
    return NULL;
}

void Burger_FindLayout (gamelayout_t *layout, const char *name)
{
    static short graphics[NUMCHUNKS], sprites[SDL_max (NUMSPRITES_LOGICAL, NUMBSPRITES)], numbers[numstates];
    static short sounds[LASTSOUND], music[LASTMUSIC];

    *layout = gamelayouts[0];
    layout->burger = !strcmp (name, "mac") ? 1 : 2;
    layout->desc = layout->burger == 1 ? "Wolfenstein 3D for the Macintosh" : "Wolfenstein 3D for the Super Nintendo";
    layout->goodtimes = true;
    layout->rules = 140;
    for (int i = 0; i < NUMCHUNKS; i++)
        graphics[i] = (short) (Burger_HasChunk (i) ? i : -1);
    for (size_t i = 0; i < lengthof(sprites); i++)
        sprites[i] = (short) i;
    for (int i = 0; i < numstates; i++)
        numbers[i] = (short) i;
    for (int i = 0; i < LASTSOUND; i++)
        sounds[i] = -1;
    for (int i = 0; i < LASTMUSIC; i++)
        music[i] = -1;
    layout->gfxmap = graphics;
    layout->sprmap = layout->sprinv = sprites;
    layout->numphysprites = NUMBSPRITES;
    layout->statemap = layout->stateinv = numbers;
    layout->numlegacystates = numstates;
    layout->soundmap = sounds;
    layout->musicmap = music;
}

bpicture_t Burger_HudShape (int set, int number, int *left, int *top)
{
    bpicture_t shape = MACGAME ? Mac_HudShape (set, number, left, top) : Snes_HudShape (number, left, top);

    if (set != 1)
        for (size_t i = 0; i < shape.pixels.size (); i++)
            shape.pixels[i] = swapped[shape.pixels[i]];
    return shape;
}

bpicture_t Burger_Picture (int number)
{
    bpicture_t picture = MACGAME ? Mac_Picture (number) : Snes_Picture (number);

    // These two are for the palette of the game
    if (number == P_PSYCHED || number == P_PAUSED)
        for (size_t i = 0; i < picture.pixels.size (); i++)
            picture.pixels[i] = swapped[picture.pixels[i]];
    return picture;
}

void Burger_Palette (int number, SDL_Color *palette)
{
    if (MACGAME)
        Mac_Palette (number, palette);
    else
        Snes_Palette (number, palette);
}

static void swapcolors (std::vector<byte> *pixels)
{
    for (size_t i = 0; i < pixels->size (); i++)
        (*pixels)[i] = swapped[(*pixels)[i]];
}

void Burger_Setup (void)
{
    TickBase = 60;
    if (MACGAME)
        Mac_Load ();
    else
        Snes_Load ();

    // The port uses the first 16 colors of the PC by their numbers, so the closest ones come to these places.
    static const byte pc[16][3] =
    {
        {0, 0, 0}, {0, 0, 170}, {0, 170, 0}, {0, 170, 170}, {170, 0, 0}, {170, 0, 170}, {170, 85, 0}, {170, 170, 170},
        {85, 85, 85}, {85, 85, 255}, {85, 255, 85}, {85, 255, 255}, {255, 85, 85}, {255, 85, 255}, {255, 255, 85}, {255, 255, 255}
    };
    SDL_Color colors[256];
    byte old[256];

    Burger_Palette (145, colors);
    for (int i = 0; i < 256; i++)
        old[i] = (byte) i;
    for (int i = 0; i < 16; i++)
    {
        const int best = i + NearestColor (colors + i, 255 - i, pc[i][0], pc[i][1], pc[i][2]);

        std::swap (colors[i], colors[best]);
        std::swap (old[i], old[best]);
    }
    for (int i = 0; i < 256; i++)
        swapped[old[i]] = (byte) i;
    memcpy (gamepal, colors, sizeof(colors));
    for (size_t i = 0; i < lengthof(bdata.walls); i++)
        swapcolors (&bdata.walls[i]);
    for (size_t i = 0; i < lengthof(bdata.sprites); i++)
        swapcolors (&bdata.sprites[i].pixels);
    bdata.ceiling = swapped[bdata.ceiling];
    bdata.floor = swapped[bdata.floor];
    Burger_SetupHud ();
    textureshift = bdata.texturesize == 128 ? 7 : bdata.texturesize == 32 ? 5 : 6;
    makestates ();
}

/*
=============================================================================

                                DRAWING

=============================================================================
*/

// The sprites have more pixels than on the PC, and they are only as wide as they have to be.
// A lamp that hangs from the ceiling and its light on the floor: nothing in between
bool Burger_FloorLight (int shape)
{
    static std::map<int, bool> known;
    const std::map<int, bool>::const_iterator found = known.find (shape);

    if (found != known.end ())
        return found->second;

    const bpicture_t &sprite = bdata.sprites[shape];
    bool above = false, between = false, below = false;

    for (int y = 0; sprite.width && y < bdata.spritesize; y++)
        for (int x = 0; x < sprite.width; x++)
            if (sprite.mask[y * sprite.width + x])
                (y * 2 < bdata.spritesize ? above : y * 64 < bdata.spritesize * FLOORLIGHTROW ? between : below) = true;
    return known[shape] = above && below && !between;
}

// from and to are rows of 64
void Burger_DrawSprite (byte *vbuf, unsigned pitch, int center, int shape, unsigned height, bool front, int from, int to)
{
    const bpicture_t &sprite = bdata.sprites[shape];
    const int size = (int) (height >> 3) * 2;                   // of the whole square

    if (size <= 0 || sprite.width == 0)
        return;

    // Everything on the Super Nintendo is wider, like the pixels of its screen
    const int width = SDL_max ((int) lround (sprite.width * size * (SNESGAME ? 320.0 / 224 : 1) / bdata.spritesize), 1);
    const int left = center - width / 2, top = viewheight / 2 - size / 2;
    const int right = SDL_min (left + width, viewwidth), bottom = SDL_min (top + size, viewheight);

    // Row by row, and a row of the sprite is only looked at once. A big one takes no longer than on the PC then.
    static std::vector<std::pair<int, int> > columns;           // on the screen, in the sprite
    static std::vector<std::pair<int, byte> > row;              // the pixels that are there
    int last = -1;

    columns.clear ();
    for (int x = SDL_max (left, 0); x < right; x++)
        if (front || wallheight[x] <= (int) height)
            columns.push_back (std::make_pair (x, (x - left) * sprite.width / width));
    for (int y = SDL_max (top + size * from / 64, 0); y < SDL_min (top + size * to / 64, bottom); y++)
    {
        const int source = (int) ((int64_t) (y - top) * bdata.spritesize / size) * sprite.width;
        byte *const line = vbuf + y * pitch;

        if (source != last)
        {
            last = source;
            row.clear ();
            for (size_t i = 0; i < columns.size (); i++)
                if (sprite.mask[source + columns[i].second])
                    row.push_back (std::make_pair (columns[i].first, sprite.pixels[source + columns[i].second]));
        }
        for (size_t i = 0; i < row.size (); i++)
            line[row[i].first] = row[i].second;
    }
}

