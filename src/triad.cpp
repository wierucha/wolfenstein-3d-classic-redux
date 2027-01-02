// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// The November 1993 prototype of Rise of the Triad: files, map, doors, actors and player. See triad.h.

#include "wl_def.h"
#include "port.h"
#include "datadir.h"
#include "triad.h"
#include <math.h>

#define MAXTRIADDOORS   64
#define MAXTRIADSTATICS 400
#define MAXTRIADACTORS  100
#define NUMTRIADAREAS   37
#define FIRSTAREA       0x6b

#define TRIADPLAYERSIZE 0x5800
#define NEARACTOR       0xc000          // actors and player keep this distance

/*
=============================================================================

                                FILES

=============================================================================
*/

struct lump_t { char name[9]; int offset, size; };

static byte *wad;
static lump_t *lumps;
static int numlumps;

static bool haswad (void)
{
    static const char *const files[] = { "ROTT.WAD", "MAPHEAD.ROT", "MAPTEMP.ROT", "NEWTABLE.DAT", "TITLE.LBM" };

    for (size_t i = 0; i < lengthof(files); i++)
    {
        char *const path = DataFilePath(files[i], "");
        FILE *const file = fopen(path, "rb");

        free(path);
        if (file == NULL)
            return false;
        fclose(file);
    }
    return true;
}

bool Triad_Find (void)
{
    BuildDataDirList();
    for (int i = 0; i < numdatadirs; i++)
    {
        datadir = datadirs[i];
        if (haswad())
            return true;
    }
    datadir = NULL;
    return false;
}

byte *Triad_ReadFile (const char *name, int *size)
{
    char *const path = DataFilePath(name, "");
    FILE *const file = fopen(path, "rb");
    long length = 0;
    byte *data = NULL;

    if (file != NULL && !fseek(file, 0, SEEK_END) && (length = ftell(file)) > 0 && !fseek(file, 0, SEEK_SET))
    {
        data = (byte *) malloc(length);
        CHECKMALLOCRESULT(data);
        if (fread(data, 1, length, file) != (size_t) length)
        {
            free(data);
            data = NULL;
        }
    }
    if (file != NULL)
        fclose(file);
    if (data == NULL)
        Quit("%s could not be read.", path);
    free(path);
    *size = (int) length;
    return data;
}

static int read16 (const byte *data)
{
    return (int16_t) (data[0] | data[1] << 8);
}

static int read32 (const byte *data)
{
    return (int32_t) (data[0] | data[1] << 8 | data[2] << 16 | (uint32_t) data[3] << 24);
}

static void loadwad (void)
{
    int size;

    wad = Triad_ReadFile("ROTT.WAD", &size);
    if (size < 12 || memcmp(wad, "IWAD", 4))
        Quit("ROTT.WAD is damaged.");

    const int count = read32(wad + 4), directory = read32(wad + 8);
    if (count <= 0 || directory < 12 || directory > size || count > (size - directory) / 16)
        Quit("ROTT.WAD is damaged.");

    numlumps = count;
    lumps = (lump_t *) calloc(numlumps, sizeof(*lumps));
    CHECKMALLOCRESULT(lumps);
    for (int i = 0; i < numlumps; i++)
    {
        const byte *const entry = wad + directory + 16 * i;

        lumps[i].offset = read32(entry);
        lumps[i].size = read32(entry + 4);
        memcpy(lumps[i].name, entry + 8, 8);
        if (lumps[i].offset < 0 || lumps[i].size < 0 || lumps[i].offset > size - lumps[i].size)
            Quit("ROTT.WAD is damaged.");
    }
}

int Triad_Lump (const char *name)
{
    for (int i = numlumps - 1; i >= 0; i--)
        if (!SDL_strncasecmp(lumps[i].name, name, 8))
            return i;
    Quit("%s is missing in ROTT.WAD.", name);
    return -1;
}

const byte *Triad_Data (int lump, int *size)
{
    if (lump < 0 || lump >= numlumps || !lumps[lump].size)
        return NULL;
    if (size != NULL)
        *size = lumps[lump].size;
    return wad + lumps[lump].offset;
}

/*
=============================================================================

                                MAP

=============================================================================
*/

word triadtiles[TRIADMAP][TRIADMAP];
bool triadseen[TRIADMAP][TRIADMAP], triadmapped[TRIADMAP][TRIADMAP];
triaddoor_t triaddoors[MAXTRIADDOORS];
int numtriaddoors;
triadstatic_t triadstatics[MAXTRIADSTATICS];
int numtriadstatics;
triadactor_t triadactors[MAXTRIADACTORS], triadplayer;
int numtriadactors;                     // used and free ones
float triadangle, triadoldangle;

static word walls[TRIADMAP][TRIADMAP], things[TRIADMAP][TRIADMAP];
static struct { int x, y, texture, frame, tics; } animatedwall;
static byte connected[NUMTRIADAREAS][NUMTRIADAREAS];
static bool awakeareas[NUMTRIADAREAS];
static int momentumx, momentumy;

// What is on a tile: like actorat of Wolfenstein. A door is there until it is open.
enum { AT_NOTHING, AT_WALL, AT_STATIC, AT_DOOR, AT_ACTOR };
static struct { byte kind; byte number; } at[TRIADMAP][TRIADMAP];

static bool inmap (int x, int y)
{
    return x >= 0 && y >= 0 && x < TRIADMAP && y < TRIADMAP;
}

static byte areaof (int x, int y)
{
    const int area = walls[x][y] - FIRSTAREA;

    return area >= 0 && area < NUMTRIADAREAS ? area : 0;
}

static void readplane (const byte *file, int size, int offset, int length, int tag, word (*plane)[TRIADMAP])
{
    if (offset < 0 || length < 2 || offset > size - length)
        Quit("MAPTEMP.ROT is damaged.");

    const byte *in = file + offset + 2, *const end = file + offset + length;

    for (int i = 0; i < TRIADMAP * TRIADMAP; )
    {
        int count = 1;

        if (end - in < 2)
            Quit("MAPTEMP.ROT is damaged.");
        if ((word) read16(in) == tag)
        {
            if (end - in < 6)
                Quit("MAPTEMP.ROT is damaged.");
            count = (word) read16(in + 2);
            in += 4;
        }
        const word value = (word) read16(in);
        in += 2;
        while (count-- > 0 && i < TRIADMAP * TRIADMAP)
        {
            plane[i % TRIADMAP][i / TRIADMAP] = value;
            i++;
        }
    }
}

static void loadmap (void)
{
    int headsize, size;
    byte *const head = Triad_ReadFile("MAPHEAD.ROT", &headsize), *const file = Triad_ReadFile("MAPTEMP.ROT", &size);
    const int map = headsize >= 6 ? read32(head + 2) : -1;

    if (map < 0 || map > size - 22 || read16(file + map + 18) != TRIADMAP || read16(file + map + 20) != TRIADMAP)
        Quit("MAPTEMP.ROT is damaged.");

    const int tag = (word) read16(head);
    readplane(file, size, read32(file + map), (word) read16(file + map + 12), tag, walls);
    readplane(file, size, read32(file + map + 4), (word) read16(file + map + 14), tag, things);
    free(head);
    free(file);
}

static void spawndoor (int x, int y, int texture)
{
    if (numtriaddoors == MAXTRIADDOORS || x < 1 || y < 1 || x >= TRIADMAP - 1 || y >= TRIADMAP - 1)
        return;

    triaddoor_t &door = triaddoors[numtriaddoors];

    memset(&door, 0, sizeof(door));
    door.texture = texture;
    door.tilex = x;
    door.tiley = y;
    door.vertical = triadtiles[x][y - 1] != 0;
    door.split = texture > Triad_Lump("DOORSTOP") - 5;
    door.action = triaddoor_t::CLOSED;
    triadtiles[x][y] = TT_DOOR | numtriaddoors;
    at[x][y].kind = AT_DOOR;
    at[x][y].number = numtriaddoors++;
    walls[x][y] = door.vertical ? walls[x - 1][y] : walls[x][y - 1];
}

// The items and decorations are in the order of the sprites
static void spawnstatic (int x, int y, int kind)
{
    enum { TORCH = 40, NUMKINDS = 61 };
    enum { BLOCK = 0x10, BONUS = 2 };
    static const byte flags[NUMKINDS] =
    {
        32, 32, 32, 32, 32, 48, 18, 18, 18, 18, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 18, 2, 2, 2, 18, 2, 2, 2, 2, 2, 2,
        2, 2, 2, 2, 2, 2, 2, 17, 17, 48, 0, 0, 0, 0, 0, 0, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 0, 16, 32, 16
    };

    if (numtriadstatics == MAXTRIADSTATICS || kind < 0 || kind >= NUMKINDS)
        return;

    triadstatic_t &item = triadstatics[numtriadstatics];

    memset(&item, 0, sizeof(item));
    item.tilex = x;
    item.tiley = y;
    item.firstlump = kind < TORCH ? Triad_Lump("YLIGHT") + kind
                   : kind == TORCH ? Triad_Lump("TORCH1") : Triad_Lump("GARBAG1") + kind - TORCH - 1;
    item.lump = item.firstlump;
    item.bonus = (flags[kind] & BONUS) != 0;
    if (kind == TORCH)
    {
        item.frames = 4;
        item.ticcount = item.tics = 2;
    }
    if (flags[kind] & BLOCK)
    {
        at[x][y].kind = AT_STATIC;
        at[x][y].number = 0;
    }
    numtriadstatics++;
}

/*
=============================================================================

                                DOORS

=============================================================================
*/

static void opendoor (int number)
{
    triaddoor_t &door = triaddoors[number];

    if (door.action == triaddoor_t::OPEN)
        door.ticcount = 0;              // stays open longer
    else
        door.action = triaddoor_t::OPENING;
}

static void connectareas (int area)
{
    for (int i = 0; i < NUMTRIADAREAS; i++)
        if (connected[area][i] && !awakeareas[i])
        {
            awakeareas[i] = true;
            connectareas(i);
        }
}

static void joinareas (const triaddoor_t &door, int change)
{
    const int dx = door.vertical ? 1 : 0, dy = door.vertical ? 0 : 1;
    const byte a = areaof(door.tilex + dx, door.tiley + dy), b = areaof(door.tilex - dx, door.tiley - dy);

    connected[a][b] += change;
    connected[b][a] += change;
    memset(awakeareas, 0, sizeof(awakeareas));
    awakeareas[triadplayer.area] = true;
    connectareas(triadplayer.area);
}

// Somebody stands on the tile beside the door but reaches into it
static bool indoorway (const triaddoor_t &door, int x, int y)
{
    const int along = door.vertical ? x : y, tile = door.vertical ? door.tilex : door.tiley;

    if ((door.vertical ? y : x) >> TILESHIFT != (door.vertical ? door.tiley : door.tilex))
        return false;
    return (along + TRIADPLAYERSIZE) >> TILESHIFT == tile || (along - TRIADPLAYERSIZE) >> TILESHIFT == tile;
}

static void closedoor (int number)
{
    triaddoor_t &door = triaddoors[number];

    if (at[door.tilex][door.tiley].kind != AT_NOTHING || indoorway(door, triadplayer.x, triadplayer.y)
        || (triadplayer.tilex == door.tilex && triadplayer.tiley == door.tiley))
    {
        return;
    }
    for (int i = 0; i < numtriadactors; i++)
        if (triadactors[i].used && indoorway(door, triadactors[i].x, triadactors[i].y))
            return;

    door.action = triaddoor_t::CLOSING;
    at[door.tilex][door.tiley].kind = AT_DOOR;
    at[door.tilex][door.tiley].number = number;
}

static void movedoors (void)
{
    enum { SPEED = 0x400, STAYOPEN = 300 };

    for (int i = 0; i < numtriaddoors; i++)
    {
        triaddoor_t &door = triaddoors[i];

        switch (door.action)
        {
            case triaddoor_t::OPEN:
                if (++door.ticcount >= STAYOPEN)
                    closedoor(i);
                break;

            case triaddoor_t::OPENING:
                if (door.position == 0)
                    joinareas(door, 1);
                door.position += SPEED;
                if (door.position >= 0xffff)
                {
                    door.position = 0xffff;
                    door.action = triaddoor_t::OPEN;
                    door.ticcount = 0;
                    at[door.tilex][door.tiley].kind = AT_NOTHING;
                }
                break;

            case triaddoor_t::CLOSING:
                if (at[door.tilex][door.tiley].kind != AT_DOOR
                    || (triadplayer.tilex == door.tilex && triadplayer.tiley == door.tiley))
                {
                    door.action = triaddoor_t::OPENING;
                    break;
                }
                door.position -= SPEED;
                if (door.position <= 0)
                {
                    door.position = 0;
                    door.action = triaddoor_t::CLOSED;
                    joinareas(door, -1);
                }
                break;

            default:
                break;
        }
    }
}

/*
=============================================================================

                                ACTORS

The sixteen kinds are those of Wolfenstein 3D and Spear of Destiny. Only the pictures of one man were
finished, so all of them look like him.

=============================================================================
*/

enum { K_DOG = 4, K_DOG2 = 5, K_FIREBALL = 100 };
enum { DIR_NONE = 8 };

enum                                    // flags
{
    AF_SHOOTABLE = 1, AF_NEVERMARK = 4, AF_FIRSTATTACK = 0x20, AF_AMBUSH = 0x40
};

enum { T_NONE, T_STAND, T_PATH, T_CHASE, T_DOGCHASE, T_FLY };
enum { A_NONE, A_SHOOT, A_LAUNCH };

static const struct { byte tics, think, action, next; } script[] =
{
#define S_STAND 0
    { 0, T_STAND, A_NONE, 0 },
#define S_PATH 1
    { 20, T_PATH, A_NONE, 2 }, { 5, T_NONE, A_NONE, 3 }, { 15, T_PATH, A_NONE, 1 },
#define S_CHASE 4
    { 10, T_CHASE, A_NONE, 5 }, { 3, T_NONE, A_NONE, 6 }, { 8, T_CHASE, A_NONE, 4 },
#define S_SHOOT 7
    { 20, T_NONE, A_NONE, 8 }, { 20, T_NONE, A_SHOOT, 9 }, { 20, T_NONE, A_NONE, S_CHASE },
#define S_LAUNCH 10
    { 6, T_NONE, A_NONE, 11 }, { 6, T_NONE, A_LAUNCH, S_CHASE },
#define S_DOGCHASE 12
    { 10, T_DOGCHASE, A_NONE, 13 }, { 3, T_NONE, A_NONE, 14 }, { 8, T_DOGCHASE, A_NONE, 12 },
#define S_JUMP 15
    { 50, T_NONE, A_NONE, S_DOGCHASE },
#define S_FLY 16
    { 6, T_FLY, A_NONE, 16 }
};

int Triad_ActorLump (const triadactor_t &ob)
{
    static int enforcer = Triad_Lump("ENF1"), fireball = Triad_Lump("FIREBALL");

    return ob.kind == K_FIREBALL ? fireball : enforcer;
}

bool Triad_ActorRotates (const triadactor_t &ob)
{
    // They face the player while they attack
    return ob.kind != K_FIREBALL && !(ob.state >= S_SHOOT && ob.state < S_DOGCHASE) && ob.state != S_JUMP;
}

static bool launches (int kind)
{
    return kind == 3 || kind == 8 || kind == 10 || kind == 11 || kind >= 13;
}

static void setstate (triadactor_t &ob, int state)
{
    ob.state = state;
    ob.ticcount = script[state].tics;
}

// The random number function of this version saves and restores every register, so it gives back
// what was in the first one before the call, and the enemies do the same thing in every game
static int norandom (int leftover)
{
    return leftover;
}

static triadactor_t *newactor (int x, int y, int kind, int state)
{
    int i = 0;

    while (i < numtriadactors && triadactors[i].used)
        i++;
    if (i == MAXTRIADACTORS)
        return NULL;
    if (i == numtriadactors)
        numtriadactors++;

    triadactor_t &ob = triadactors[i];

    memset(&ob, 0, sizeof(ob));
    ob.used = true;
    ob.kind = kind;
    ob.state = state;
    ob.ticcount = script[state].tics ? norandom(0x666d8 + (i + 1) * 0x60) % script[state].tics : 0;
    ob.dir = DIR_NONE;
    ob.tilex = x;
    ob.tiley = y;
    ob.x = ob.oldx = (x << TILESHIFT) + TILEGLOBAL / 2;
    ob.y = ob.oldy = (y << TILESHIFT) + TILEGLOBAL / 2;
    ob.area = areaof(x, y);
    ob.flags = AF_SHOOTABLE;
    return &ob;
}

static void mark (const triadactor_t &ob)
{
    at[ob.tilex][ob.tiley].kind = AT_ACTOR;
    at[ob.tilex][ob.tiley].number = (byte) (&ob - triadactors);
}

static void spawnstand (int x, int y, int kind, int dir, bool ambush)
{
    triadactor_t *const ob = newactor(x, y, kind, S_STAND);

    if (ob == NULL)
        return;
    ob->speed = 0x200;
    ob->dir = dir * 2;
    if (ambush)
        ob->flags |= AF_AMBUSH;
    mark(*ob);
}

static void spawnpatrol (int x, int y, int kind, int dir)
{
    static const signed char dx[4] = { 1, 0, -1, 0 }, dy[4] = { 0, -1, 0, 1 };
    triadactor_t *const ob = newactor(x, y, kind, S_PATH);

    if (ob == NULL)
        return;
    ob->speed = kind == K_DOG || kind == K_DOG2 ? 1500 : 0x200;
    ob->dir = dir * 2;
    ob->distance = TILEGLOBAL;
    ob->active = true;
    ob->tilex += dx[dir];
    ob->tiley += dy[dir];
    mark(*ob);
}

// Tries to go in ob.dir. The way over the corner of a tile is never free in this version.
static bool trywalk (triadactor_t &ob)
{
    static const signed char dx[8] = { 1, 1, 0, -1, -1, -1, 0, 1 }, dy[8] = { 0, -1, -1, -1, 0, 1, 1, 1 };

    if (ob.dir >= DIR_NONE || (ob.dir & 1))
        return false;

    const int x = ob.tilex + dx[ob.dir], y = ob.tiley + dy[ob.dir];
    int door = -1;

    if (!inmap(x, y))
        return false;
    switch (at[x][y].kind)
    {
        case AT_WALL:
        case AT_STATIC:
            return false;
        case AT_DOOR:
            door = at[x][y].number;
            break;
        case AT_ACTOR:
            if (triadactors[at[x][y].number].active)
                return false;
            break;
        default:
            break;
    }

    ob.tilex = x;
    ob.tiley = y;
    if (door >= 0)
    {
        opendoor(door);
        ob.distance = -1 - door;
        return true;
    }
    ob.distance = TILEGLOBAL;
    ob.area = areaof(x, y);
    return true;
}

static byte opposite (byte dir)
{
    return dir >= DIR_NONE ? DIR_NONE : dir ^ 4;
}

static void dodgedir (triadactor_t &ob)
{
    byte turnaround = opposite(ob.dir), tries[4];

    if (ob.flags & AF_FIRSTATTACK)
    {
        turnaround = DIR_NONE;          // it may turn around when it sees the player
        ob.flags &= ~AF_FIRSTATTACK;
    }

    const int dx = triadplayer.tilex - ob.tilex, dy = triadplayer.tiley - ob.tiley;

    tries[0] = dx < 1 ? 4 : 0;
    tries[1] = dy < 1 ? 2 : 6;
    tries[2] = opposite(tries[0]);
    tries[3] = opposite(tries[1]);

    bool swapped = abs(dx) > abs(dy);
    if (norandom(swapped ? tries[2] << 8 | tries[3] : abs(dy)) < 128)
        swapped = !swapped;
    if (swapped)
    {
        byte t = tries[0]; tries[0] = tries[1]; tries[1] = t;
        t = tries[2]; tries[2] = tries[3]; tries[3] = t;
    }

    for (int i = 0; i < 4; i++)
        if (tries[i] != turnaround)
        {
            ob.dir = tries[i];
            if (trywalk(ob))
                return;
        }
    ob.dir = turnaround;
    if (!trywalk(ob))
        ob.dir = DIR_NONE;
}

static void chasedir (triadactor_t &ob)
{
    const byte olddir = ob.dir, turnaround = opposite(olddir);
    const int dx = triadplayer.tilex - ob.tilex, dy = triadplayer.tiley - ob.tiley;
    byte tries[2] = { (byte) (dx > 0 ? 0 : dx < 0 ? 4 : DIR_NONE), (byte) (dy > 0 ? 6 : dy < 0 ? 2 : DIR_NONE) };

    if (abs(dy) > abs(dx))
    {
        const byte t = tries[0]; tries[0] = tries[1]; tries[1] = t;
    }
    for (int i = 0; i < 2; i++)
        if (tries[i] != DIR_NONE && tries[i] != turnaround)
        {
            ob.dir = tries[i];
            if (trywalk(ob))
                return;
        }

    ob.dir = olddir;
    if (trywalk(ob))
        return;

    const bool down = norandom(0x68e00) <= 128;     // an address
    for (int i = 0; i < 3; i++)
    {
        const byte dir = down ? 4 - i : 2 + i;

        if (dir != turnaround)
        {
            ob.dir = dir;
            if (trywalk(ob))
                return;
        }
    }
    ob.dir = turnaround;
    if (!trywalk(ob))
        ob.dir = DIR_NONE;
}

static void moveactor (triadactor_t &ob, int move)
{
    static const signed char dx[8] = { 1, 1, 0, -1, -1, -1, 0, 1 }, dy[8] = { 0, -1, -1, -1, 0, 1, 1, 1 };

    if (ob.dir >= DIR_NONE)
        return;

    const int x = ob.x + dx[ob.dir] * move, y = ob.y + dy[ob.dir] * move;

    if (abs(x - triadplayer.x) <= NEARACTOR && abs(y - triadplayer.y) <= NEARACTOR)
        return;                         // not into the player
    ob.x = x;
    ob.y = y;
    ob.distance -= move;
}

static void centeractor (triadactor_t &ob)
{
    ob.x = (ob.tilex << TILESHIFT) + TILEGLOBAL / 2;
    ob.y = (ob.tiley << TILESHIFT) + TILEGLOBAL / 2;
}

// Even an open door is in the way. Checked along both axes like in Wolfenstein.
static bool checkline (const triadactor_t &ob)
{
    const int from[2] = { ob.x >> 8, ob.y >> 8 }, to[2] = { triadplayer.x >> 8, triadplayer.y >> 8 };

    for (int axis = 0; axis < 2; axis++)
    {
        const int other = !axis, end = to[axis] >> 8;
        int tile = from[axis] >> 8;

        if (tile == end)
            continue;

        const int step = tile < end ? 1 : -1;
        const int partial = step > 0 ? 0x100 - (from[axis] & 0xff) : from[axis] & 0xff;
        int slope = (to[other] - from[other]) * 0x100 / abs(to[axis] - from[axis]);

        slope = slope > 0x7fff ? 0x7fff : slope < -0x7fff ? -0x7fff : slope;
        int along = from[other] + ((partial * slope) >> 8);
        do
        {
            tile += step;
            const int x = axis ? along >> 8 : tile, y = axis ? tile : along >> 8;
            if (!inmap(x, y) || triadtiles[x][y])
                return false;
            along += slope;
        } while (tile != end);
    }
    return true;
}

static bool seesplayer (const triadactor_t &ob)
{
    const int dx = triadplayer.x - ob.x, dy = triadplayer.y - ob.y;

    if (abs(dx) < 0x18000 && abs(dy) < 0x18000)
        return true;
    if ((ob.dir == 0 && dx < 0) || (ob.dir == 2 && dy > 0) || (ob.dir == 4 && dx > 0) || (ob.dir == 6 && dy < 0))
        return false;                   // behind it
    return checkline(ob);
}

// Returns true if it starts to attack now
static bool sightplayer (triadactor_t &ob)
{
    static const byte faster[16] = { 3, 3, 5, 3, 2, 3, 4, 5, 3, 3, 3, 3, 7, 7, 7, 10 };

    if (!ob.reaction)
    {
        if (seesplayer(ob))
            ob.reaction = norandom(ob.kind) / 4 + 1;
        return false;
    }
    if (--ob.reaction > 0)
        return false;

    setstate(ob, ob.kind == K_DOG || ob.kind == K_DOG2 ? S_DOGCHASE : S_CHASE);
    ob.speed *= faster[ob.kind & 15];
    if (ob.distance < 0)
        ob.distance = 0;                // forget the door
    ob.flags = (ob.flags & ~AF_AMBUSH) | AF_FIRSTATTACK;
    return true;
}

// Returns true while it waits
static bool waitsfordoor (triadactor_t &ob)
{
    if (ob.distance >= 0)
        return false;

    const int door = -1 - ob.distance;

    opendoor(door);
    if (triaddoors[door].action != triaddoor_t::OPEN)
        return true;
    ob.distance = TILEGLOBAL;
    ob.area = areaof(ob.tilex, ob.tiley);
    return false;
}

static void pathdir (triadactor_t &ob)
{
    const int arrow = things[ob.tilex][ob.tiley] - 0x48;

    if (arrow >= 0 && arrow < 8)
        ob.dir = arrow;
    if (!trywalk(ob))
        ob.dir = DIR_NONE;
}

static void t_path (triadactor_t &ob)
{
    if (sightplayer(ob))
        return;
    if (ob.dir == DIR_NONE)
        pathdir(ob);

    for (int move = ob.speed; move && ob.dir != DIR_NONE; )
    {
        if (waitsfordoor(ob))
            return;
        if (move < ob.distance)
        {
            moveactor(ob, move);
            return;
        }
        centeractor(ob);
        move -= ob.distance;
        pathdir(ob);
    }
}

static void t_chase (triadactor_t &ob)
{
    if (checkline(ob))
    {
        setstate(ob, launches(ob.kind) ? S_LAUNCH : S_SHOOT);
        return;
    }
    if (ob.dir == DIR_NONE)
        chasedir(ob);

    for (int move = ob.speed; move && ob.dir != DIR_NONE; )
    {
        if (waitsfordoor(ob))
            return;
        if (move < ob.distance)
        {
            moveactor(ob, move);
            return;
        }
        centeractor(ob);
        move -= ob.distance;
        chasedir(ob);
    }
}

static void t_dogchase (triadactor_t &ob)
{
    if (ob.dir == DIR_NONE)
        dodgedir(ob);

    for (int move = ob.speed; move && ob.dir != DIR_NONE; )
    {
        if (abs(triadplayer.x - ob.x) - move <= NEARACTOR && abs(triadplayer.y - ob.y) - move <= NEARACTOR)
        {
            setstate(ob, S_JUMP);
            return;
        }
        if (waitsfordoor(ob))
            return;
        if (move < ob.distance)
        {
            moveactor(ob, move);
            return;
        }
        centeractor(ob);
        move -= ob.distance;
        dodgedir(ob);
    }
}

static void launch (const triadactor_t &from)
{
    triadactor_t *const ob = newactor(from.tilex, from.tiley, K_FIREBALL, S_FLY);

    if (ob == NULL)
        return;
    ob->x = ob->oldx = from.x;
    ob->y = ob->oldy = from.y;
    ob->flags = AF_NEVERMARK;
    ob->active = true;
    ob->speed = 0x2000;
    ob->angle = (int) lround(atan2((double) (from.y - triadplayer.y), (double) (triadplayer.x - from.x)) * 180 / M_PI);
}

// Returns false when it hits something. Nobody is hurt yet.
static bool t_fly (triadactor_t &ob)
{
    enum { SIZE = 0x2000 };

    ob.x += (int) (ob.speed * cos(ob.angle * M_PI / 180));
    ob.y -= (int) (ob.speed * sin(ob.angle * M_PI / 180));

    for (int y = (ob.y - SIZE) >> TILESHIFT; y <= (ob.y + SIZE) >> TILESHIFT; y++)
        for (int x = (ob.x - SIZE) >> TILESHIFT; x <= (ob.x + SIZE) >> TILESHIFT; x++)
            if (!inmap(x, y) || (at[x][y].kind != AT_NOTHING && at[x][y].kind != AT_ACTOR))
                return false;
    if (abs(ob.x - triadplayer.x) < NEARACTOR && abs(ob.y - triadplayer.y) < NEARACTOR)
        return false;

    ob.tilex = ob.x >> TILESHIFT;
    ob.tiley = ob.y >> TILESHIFT;
    return true;
}

static void think (triadactor_t &ob)
{
    switch (script[ob.state].think)
    {
        case T_STAND:
            sightplayer(ob);
            break;
        case T_PATH:
            t_path(ob);
            break;
        case T_CHASE:
            t_chase(ob);
            break;
        case T_DOGCHASE:
            t_dogchase(ob);
            break;
        case T_FLY:
            ob.used = t_fly(ob);
            break;
        default:
            break;
    }
}

static void doactor (triadactor_t &ob)
{
    ob.oldx = ob.x;
    ob.oldy = ob.y;
    if (!ob.active && triadseen[ob.tilex][ob.tiley])
        ob.active = true;
    if (!ob.active && !awakeareas[ob.area])
        return;

    const bool marks = !(ob.flags & AF_NEVERMARK);

    if (marks && at[ob.tilex][ob.tiley].kind == AT_ACTOR)
        at[ob.tilex][ob.tiley].kind = AT_NOTHING;

    if (script[ob.state].tics && --ob.ticcount < 1)
    {
        if (script[ob.state].action == A_LAUNCH)
            launch(ob);
        setstate(ob, script[ob.state].next);
    }
    think(ob);

    // The tile of a door belongs to the door until it is open
    if (marks && ob.used && at[ob.tilex][ob.tiley].kind != AT_DOOR)
        mark(ob);
}

/*
=============================================================================

                                PLAYER

=============================================================================
*/

// Closed doors do not stop the player, this version has no key to open them.
static bool trymove (int x, int y)
{
    int left = (x - TRIADPLAYERSIZE) >> TILESHIFT, right = (x + TRIADPLAYERSIZE) >> TILESHIFT;
    int top = (y - TRIADPLAYERSIZE) >> TILESHIFT, bottom = (y + TRIADPLAYERSIZE) >> TILESHIFT;

    for (int j = top; j <= bottom; j++)
        for (int i = left; i <= right; i++)
            if (!inmap(i, j) || at[i][j].kind == AT_WALL || at[i][j].kind == AT_STATIC)
                return false;

    for (int i = 0; i < numtriadactors; i++)
    {
        const triadactor_t &ob = triadactors[i];

        if (ob.used && (ob.flags & AF_SHOOTABLE) && abs(x - ob.x) <= NEARACTOR && abs(y - ob.y) <= NEARACTOR
            // Do not get stuck if they are too close already
            && abs(x - ob.x) + abs(y - ob.y) <= abs(triadplayer.x - ob.x) + abs(triadplayer.y - ob.y))
        {
            return false;
        }
    }
    return true;
}

static int slowdown (int momentum)
{
    enum { FRICTION = 1500, FASTEST = 20000 };

    if (abs(momentum) > FASTEST)
        return momentum > 0 ? FASTEST : -FASTEST;
    if (abs(momentum) < FRICTION)
        return 0;
    return momentum > 0 ? momentum - FRICTION : momentum + FRICTION;
}

static void moveplayer (void)
{
    triadplayer.oldx = triadplayer.x;
    triadplayer.oldy = triadplayer.y;

    if (trymove(triadplayer.x + momentumx, triadplayer.y + momentumy))
    {
        triadplayer.x += momentumx;
        triadplayer.y += momentumy;
    }
    else if (trymove(triadplayer.x, triadplayer.y + momentumy))
    {
        triadplayer.y += momentumy;
        momentumx = -momentumx / 2;     // bounces off the wall
    }
    else if (trymove(triadplayer.x + momentumx, triadplayer.y))
    {
        triadplayer.x += momentumx;
        momentumy = -momentumy / 2;
    }
    else
    {
        momentumx = -momentumx / 2;
        momentumy = -momentumy / 2;
    }
    momentumx = slowdown(momentumx);
    momentumy = slowdown(momentumy);

    triadplayer.tilex = triadplayer.x >> TILESHIFT;
    triadplayer.tiley = triadplayer.y >> TILESHIFT;

    const byte area = areaof(triadplayer.tilex, triadplayer.tiley);
    if (area != triadplayer.area)
    {
        // Through a closed door: the room behind it wakes up
        triadplayer.area = area;
        memset(awakeareas, 0, sizeof(awakeareas));
        awakeareas[area] = true;
        connectareas(area);
    }
}

// Pushes into a direction, the pad can also walk slowly
static void thrust (float angle, int force, float amount)
{
    const float c = cosf(angle * (float) M_PI / 180), s = sinf(angle * (float) M_PI / 180);

    if (amount < 1 && momentumx * c - momentumy * s >= amount * 20000)
        return;
    momentumx += (int) (force * c);
    momentumy -= (int) (force * s);
}

static int turnspeed = 3;               // degrees in a step

static void readcontrols (void)
{
    enum { WALK = 5000, RUN = 15000 };
    const bool strafe = Keyboard[sc_Alt], run = Keyboard[sc_Space] || Keyboard[sc_LShift] || Keyboard[sc_RShift];
    const bool modern = port_moderncontrols != 0;
    const int force = run ? RUN : WALK;
    int mousex, mousey;

    triadoldangle = triadangle;

    if (Keyboard[sc_LeftArrow])
    {
        if (strafe)
            thrust(triadangle + 90, force, 1);
        else
            triadangle += turnspeed;
    }
    if (Keyboard[sc_RightArrow])
    {
        if (strafe)
            thrust(triadangle - 90, force, 1);
        else
            triadangle -= turnspeed;
    }
    if (Keyboard[sc_UpArrow] || (modern && Keyboard[sc_W]))
        thrust(triadangle, force, 1);
    if (Keyboard[sc_DownArrow] || (modern && Keyboard[sc_S]))
        thrust(triadangle + 180, force, 1);
    if (modern && Keyboard[sc_A])
        thrust(triadangle + 90, force, 1);
    if (modern && Keyboard[sc_D])
        thrust(triadangle - 90, force, 1);

    GetRelativeMouseState(&mousex, &mousey);
    if (IN_SteamDeck())
        mousex = IN_TouchpadMouse(mousex);
    triadangle -= mousex * 0.12f + IN_TouchpadTurn();

    float movex, movey, turnx;
    IN_GetPadSticks(&movex, &movey, &turnx);
    if (port_sticks == STICKS_CLASSIC)
    {
        const float swap = movex;
        movex = turnx;
        turnx = swap;
    }
    const float amount = sqrtf(movex * movex + movey * movey);
    if (amount > 0)
        thrust(triadangle - 90 + atan2f(-movey, movex) * 180 / (float) M_PI, WALK, amount < 1 ? amount * 0.999f : 1);
    triadangle -= turnx * (0.35f + 0.65f * fabsf(turnx)) * (2.5f + 0.6f * port_turnspeed);
}

/*
=============================================================================

                                GAME

=============================================================================
*/

static void spawnthings (void)
{
    // Numbers in the map: the first of four directions, kind, how it stands there
    enum { STAND, AMBUSH, PATROL };
    static const struct { word first; byte kind, how; } actors[] =
    {
        { 0x6c, 0, STAND }, { 0x70, 0, PATROL }, { 0x74, 0, AMBUSH }, { 0x90, 2, STAND }, { 0x94, 2, PATROL },
        { 0x98, 2, AMBUSH }, { 0xb4, 6, STAND }, { 0xb8, 6, PATROL }, { 0xbc, 6, AMBUSH }, { 0xd8, 3, STAND },
        { 0xdc, 3, PATROL }, { 0xe0, 3, AMBUSH }, { 0x100, 5, PATROL }, { 0x120, 8, STAND }, { 0x124, 8, PATROL },
        { 0x128, 8, AMBUSH }, { 0x144, 7, STAND }, { 0x148, 7, PATROL }, { 0x14c, 7, AMBUSH }, { 0x168, 9, STAND },
        { 0x16c, 9, PATROL }, { 0x170, 9, AMBUSH }, { 0x18c, 10, STAND }, { 0x190, 10, PATROL }, { 0x194, 10, AMBUSH }
    };
    static const struct { word first, last; byte kind; } statics[] =
    {
        { 0x17, 0x3f, 0 }, { 0xe4, 0xe9, 41 }, { 0xf6, 0xfb, 47 }, { 0x108, 0x10d, 53 }, { 0x11a, 0x11b, 59 }
    };

    for (int y = 0; y < TRIADMAP; y++)
        for (int x = 0; x < TRIADMAP; x++)
        {
            const word thing = things[x][y];

            if (thing >= 0x13 && thing <= 0x16)
            {
                triadplayer.x = triadplayer.oldx = (x << TILESHIFT) + TILEGLOBAL / 2;
                triadplayer.y = triadplayer.oldy = (y << TILESHIFT) + TILEGLOBAL / 2;
                triadplayer.tilex = x;
                triadplayer.tiley = y;
                triadplayer.area = areaof(x, y);
                triadangle = triadoldangle = (float) ((0x14 - thing) * 90);
                memset(awakeareas, 0, sizeof(awakeareas));
                awakeareas[triadplayer.area] = true;
            }
            else if (thing >= 0x63 && thing <= 0x66)
                spawnstand(x, y, thing - 0x63 + 12, 0, true);
            else if (thing == 0x78)
                spawnstand(x, y, 1, 0, false);

            for (size_t i = 0; i < lengthof(statics); i++)
                if (thing >= statics[i].first && thing <= statics[i].last)
                    spawnstatic(x, y, thing - statics[i].first + statics[i].kind);

            for (size_t i = 0; i < lengthof(actors); i++)
                if (thing >= actors[i].first && thing < actors[i].first + 4)
                {
                    const int dir = thing - actors[i].first;

                    if (actors[i].how == PATROL)
                        spawnpatrol(x, y, actors[i].kind, dir);
                    else
                        spawnstand(x, y, actors[i].kind, dir, actors[i].how == AMBUSH);
                }
        }
}

void Triad_StartLevel (void)
{
    loadmap();
    memset(triadtiles, 0, sizeof(triadtiles));
    memset(triadmapped, 0, sizeof(triadmapped));
    memset(at, 0, sizeof(at));
    memset(connected, 0, sizeof(connected));
    memset(&animatedwall, 0, sizeof(animatedwall));
    memset(&triadplayer, 0, sizeof(triadplayer));
    numtriaddoors = numtriadstatics = numtriadactors = 0;
    momentumx = momentumy = 0;

    const int firstwall = Triad_Lump("WALLSTRT"), firstmasked = Triad_Lump("MASKSTRT");

    for (int y = 0; y < TRIADMAP; y++)
        for (int x = 0; x < TRIADMAP; x++)
        {
            const word wall = walls[x][y];

            if (wall >= 1 && wall <= 0x1c)
                triadtiles[x][y] = firstwall + wall;
            else if (wall >= 0x24 && wall <= 0x2c)
                triadtiles[x][y] = firstwall + wall - 7;
            else if (wall >= 0xa2 && wall <= 0xa7)
                triadtiles[x][y] = (firstmasked + wall - 0xa1) | TT_MASKED;
            if (triadtiles[x][y])
                at[x][y].kind = AT_WALL;
            if (wall == 0x2c)
            {
                // The number of this wall fell behind the last one when walls were added. It shows four pictures.
                animatedwall.x = x;
                animatedwall.y = y;
                animatedwall.texture = Triad_Lump("ELEVSTRT") + 1;
                triadtiles[x][y] = animatedwall.texture;
            }
        }

    const int firstdoor = Triad_Lump("DOORSTRT");
    for (int y = 0; y < TRIADMAP; y++)
        for (int x = 0; x < TRIADMAP; x++)
            if (walls[x][y] >= 0x5a && walls[x][y] <= 0x65)
                spawndoor(x, y, walls[x][y] - 0x59 + firstdoor);

    spawnthings();
}

static void animate (void)
{
    for (int i = 0; i < numtriadstatics; i++)
    {
        triadstatic_t &item = triadstatics[i];

        if (item.frames && item.ticcount-- <= 0)
        {
            item.frame = (item.frame + 1) % item.frames;
            item.lump = item.firstlump + item.frame;
            item.ticcount = item.tics;
        }
    }
    if (animatedwall.texture && ++animatedwall.tics > 5)
    {
        animatedwall.tics = 0;
        animatedwall.frame = (animatedwall.frame + 1) % 4;
        triadtiles[animatedwall.x][animatedwall.y] = animatedwall.texture + animatedwall.frame;
    }
}

static void step (void)
{
    readcontrols();
    movedoors();
    moveplayer();
    for (int i = 0; i < numtriadactors; i++)
        if (triadactors[i].used)
            doactor(triadactors[i]);
    animate();
}

static bool pressed (ScanCode key)
{
    const bool result = Keyboard[key];

    Keyboard[key] = false;
    return result;
}

// Returns false if the menu was called
static bool checkkeys (void)
{
    enum { UP = 1 << 12, DOWN = 1 << 14, BACK = 1 << 8, START = 1 << 9 };
    static int held;
    const int buttons = IN_JoyButtons(), down = buttons & ~held;

    held = buttons;
    if (pressed(sc_Escape) || (down & START))
        return false;

    if (pressed(sc_Enter) || (down & DOWN))
        triadplanes = !triadplanes;
    if (pressed(sc_BackSpace) || pressed(sc_Tab) || (down & (UP | BACK)))
    {
        Triad_ShowMap();
        Triad_WaitRelease();
    }
    for (int i = 0; i < 3; i++)
        if (pressed((ScanCode) (sc_1 + i)))
            turnspeed = i + 1;

    if (pressed(sc_7))
    {
        triadviewwidth = 304;
        triadviewheight = 152;
    }
    if (pressed(sc_8))
    {
        triadviewwidth = 320;
        triadviewheight = 160;
    }
    if (pressed(sc_9) && triadviewheight > 20)
        triadviewheight -= 2;
    if (pressed(sc_0) && triadviewheight < 200)
        triadviewheight += 2;
    if (pressed(SDLK_MINUS) && triadviewwidth > 32)
        triadviewwidth -= 16;
    if (pressed(SDLK_EQUALS) && triadviewwidth < 320)
        triadviewwidth += 16;
    return true;
}

static void play (void)
{
    Uint64 last = SDL_GetTicksNS();
    const Uint64 length = SDL_NS_PER_SECOND / TRIADSTEPS;

    GetRelativeMouseState(NULL, NULL);
    ingame = true;
    IN_UpdateGrab();
    while (1)
    {
        IN_ProcessEvents();
        Paused = false;                 // nothing can happen to the player here, and it would release the mouse
        if (!checkkeys())
            break;

        Uint64 now = SDL_GetTicksNS();
        if (now - last > 5 * length)
            last = now - length;        // after a pause or the map
        while (now - last >= length)
        {
            step();
            last += length;
        }
        if (port_smooth)
            Triad_DrawView((float) (now - last) / length);
        else
        {
            Triad_DrawView(1);
            now = SDL_GetTicksNS();
            if (now - last < length)
                VL_Delay((int) ((length - (now - last)) / SDL_NS_PER_MS) + 1);
        }
    }
    ingame = false;
    IN_UpdateGrab();
}

void Triad_Run (void)
{
    loadwad();
    Triad_InitDraw();
    mouseenabled = joystickenabled = true;
    if (!param_nowait)
        Triad_Title();

    for (bool started = false; ; )
        switch (Triad_Menu(started))
        {
            case TRIADMENU_NEWGAME:
                Triad_StartLevel();
                started = true;
                play();
                break;
            case TRIADMENU_BACK:
                play();
                break;
            default:
                Triad_Title();
                break;
        }
}
