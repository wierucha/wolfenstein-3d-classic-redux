// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Imports the saved games of the DOS version 1.4 that Steam ships, and of Spear of Destiny 1.0.
//
// They contain 16-bit addresses of wolf3d.exe and spear.exe. The tables below translate them, a
// save of any other version does not fit and is refused. The result is the format of SaveTheGame(),
// where states and sprites have the numbers of the original as well.

#include "wl_def.h"
#include "port.h"
#include <sys/stat.h>
#include <string>
#include <vector>

int32_t DoChecksum (byte *source, unsigned size, int32_t checksum);     // wl_main.cpp

struct staterange { word address; short first, count; };

// Where the actor states are in the data segment, 16 bytes each
static const staterange wolfstates[] =
{
    { 0x190c, 1, 1 }, { 0x191c, 2, 1 }, { 0x1bfa, 3, 172 }, { 0x26cc, 175, 120 }, { 0x2e54, 295, 11 }
};
static const staterange spearstates[] =
{
    { 0x17ac, 1, 1 }, { 0x17bc, 2, 1 }, { 0x1aaa, 3, 134 }, { 0x231c, 137, 128 }
};
static const staterange spear10states[] =
{
    { 0x1712, 1, 1 }, { 0x1722, 2, 1 }, { 0x1a10, 3, 134 }, { 0x2282, 137, 128 }
};
static const struct
{
    const char *ext;
    const staterange *states;
    int numstates;
    word statobjlist;           // address of the first static object
    int levelratios;
} versions[] =
{
    { "wl6", wolfstates, lengthof(wolfstates), 0x893c, 8 },
    { "sod", spearstates, lengthof(spearstates), 0x853c, 20 },
    { "sod", spear10states, lengthof(spear10states), 0x78aa, 20 }
};

// Reads the little endian 16-bit structures, their longs are not aligned
class reader
{
public:
    reader(const std::vector<byte> &data) : d(data), pos(0), ok(true) {}

    byte u8 (void)
    {
        if (pos >= d.size())
        {
            ok = false;
            return 0;
        }
        return d[pos++];
    }
    word u16 (void) { const word low = u8(); return low | u8() << 8; }
    short s16 (void) { return (short) u16(); }
    int32_t s32 (void) { const uint32_t low = u16(); return (int32_t) (low | (uint32_t) u16() << 16); }
    void skip (int n) { while (n--) u8(); }

    // Adds the checksum of the bytes since start like the original
    void check (size_t start)
    {
        for (size_t i = start; i + 1 < pos && ok; i++)
            sum += d[i] ^ d[i + 1];
    }

    const std::vector<byte> &d;
    size_t pos;
    bool ok;
    int32_t sum = 0;
};

static int statenumber (int version, word address)
{
    for (int i = 0; i < versions[version].numstates; i++)
    {
        const staterange &r = versions[version].states[i];
        const int offset = address - r.address;

        if (offset >= 0 && offset < r.count * 16 && offset % 16 == 0)
            return r.first + offset / 16;
    }
    return -1;
}

static bool readfile (const char *path, std::vector<byte> &data)
{
    FILE *const file = fopen(path, "rb");
    byte buffer[4096];
    size_t n;

    if (file == NULL)
        return false;
    data.clear();
    while ((n = fread(buffer, 1, sizeof(buffer), file)) > 0 && data.size() < 1000000)
        data.insert(data.end(), buffer, buffer + n);
    fclose(file);
    return true;
}

static void append (std::vector<byte> &out, const void *data, size_t size)
{
    out.insert(out.end(), (const byte *) data, (const byte *) data + size);
}

// Converts the save, returns false if it is not one of this version or damaged.
static bool convert (const std::vector<byte> &data, int version, std::vector<byte> &out)
{
    reader in(data);
    int checksum = 0;
    size_t start;

    out.clear();
    // Appends a part that belongs to the checksum of the port
    #define PUT(ptr, size) { append(out, ptr, size); checksum = DoChecksum((byte *) (ptr), size, checksum); }

    // Name
    char name[32] = "";
    bool ended = false;
    for (int i = 0; i < 32; i++)
    {
        const char c = (char) in.u8();

        if (c == '\0' || i == 31)
            ended = true;                       // the original leaves garbage behind the name
        if (!ended)
            name[i] = c;
    }
    append(out, name, sizeof(name));

    // State of the game
    gametype gs;
    memset(&gs, 0, sizeof(gs));
    start = in.pos;
    gs.difficulty = in.s16();
    gs.mapon = in.s16();
    gs.oldscore = in.s32();
    gs.score = in.s32();
    gs.nextextra = in.s32();
    gs.lives = in.s16();
    gs.health = in.s16();
    gs.ammo = in.s16();
    gs.keys = in.s16();
    gs.bestweapon = (weapontype) in.s16();
    gs.weapon = (weapontype) in.s16();
    gs.chosenweapon = (weapontype) in.s16();
    gs.faceframe = in.s16();
    gs.attackframe = in.s16();
    gs.attackcount = in.s16();
    gs.weaponframe = in.s16();
    gs.episode = in.s16();
    gs.secretcount = in.s16();
    gs.treasurecount = in.s16();
    gs.killcount = in.s16();
    gs.secrettotal = in.s16();
    gs.treasuretotal = in.s16();
    gs.killtotal = in.s16();
    gs.TimeCount = in.s32();
    gs.killx = in.s32();
    gs.killy = in.s32();
    gs.victoryflag = in.s16() != 0;
    in.check(start);

    if (!in.ok || gs.difficulty < 0 || gs.difficulty > 3 || gs.episode < 0 || gs.episode > 5
        || gs.mapon < 0 || gs.mapon > (version ? 20 : 9) || gs.weapon < wp_knife || gs.weapon > wp_chaingun
        || gs.bestweapon < wp_knife || gs.bestweapon > wp_chaingun
        || gs.chosenweapon < wp_knife || gs.chosenweapon > wp_chaingun)
        return false;
    PUT(&gs, sizeof(gs));

    // Results of the levels
    std::vector<LRstruct> ratios(versions[version].levelratios);
    start = in.pos;
    for (LRstruct &r : ratios)
    {
        r.kill = in.s16();
        r.secret = in.s16();
        r.treasure = in.s16();
        r.time = in.s32();
    }
    in.check(start);
    PUT(&ratios[0], sizeof(LRstruct) * ratios.size());

    // Walls and actors on the map
    static byte tiles[MAPSIZE][MAPSIZE];
    static word onmap[MAPSIZE][MAPSIZE];
    start = in.pos;
    for (int x = 0; x < MAPSIZE; x++)
        for (int y = 0; y < MAPSIZE; y++)
            tiles[x][y] = in.u8();
    in.check(start);
    start = in.pos;
    for (int x = 0; x < MAPSIZE; x++)
        for (int y = 0; y < MAPSIZE; y++)
            onmap[x][y] = in.u16();
    in.check(start);

    byte connect[NUMAREAS * NUMAREAS];
    boolean byplayer[NUMAREAS];
    for (byte &c : connect)
        c = in.u8();
    for (boolean &b : byplayer)
        b = in.s16() != 0;

    // Actors. Their old addresses follow from the links between them.
    std::vector<objtype> actors;
    std::vector<word> addresses;
    word next = 0;
    while (1)
    {
        objtype ob;

        memset(&ob, 0, sizeof(ob));
        ob.active = (activetype) in.s16();
        ob.ticcount = in.s16();
        ob.obclass = (classtype) in.s16();
        const word state = in.u16();
        ob.flags = in.u8();
        in.skip(1);
        ob.distance = in.s32();
        ob.dir = (dirtype) in.s16();
        ob.x = in.s32();
        ob.y = in.s32();
        ob.tilex = in.u16();
        ob.tiley = in.u16();
        ob.areanumber = in.u8();
        in.skip(1);
        ob.viewx = in.s16();
        ob.viewheight = in.u16();
        ob.transx = in.s32();
        ob.transy = in.s32();
        ob.angle = in.s16();
        ob.hitpoints = in.s16();
        ob.speed = in.s32();
        ob.temp1 = in.s16();
        ob.temp2 = in.s16();
        ob.hidden = in.s16();
        const word nextlink = in.u16(), prevlink = in.u16();

        if (!in.ok)
            return false;
        if (ob.active == ac_badobject)
            break;

        const int number = statenumber(version, state);
        if (number < 0 || actors.size() >= MAXACTORS || ob.tilex >= MAPSIZE || ob.tiley >= MAPSIZE)
            return false;
        ob.state = (statetype *) (intptr_t) number;

        if (actors.size() == 1)
            addresses[0] = prevlink;            // nobody points to the player before
        addresses.push_back(next);
        next = nextlink;
        actors.push_back(ob);
    }
    if (actors.empty())
        return false;

    // Items
    static statobj_t statics[MAXSTATS];
    start = in.pos;
    const int laststatic = (word) (in.u16() - versions[version].statobjlist);
    in.check(start);
    if (laststatic % 8 != 0 || laststatic / 8 > MAXSTATS)
        return false;
    start = in.pos;
    for (statobj_t &s : statics)
    {
        memset(&s, 0, sizeof(s));
        s.tilex = in.u8();
        s.tiley = in.u8();
        const word visspot = in.u16();
        s.shapenum = in.s16();
        s.flags = in.u8();
        s.itemnumber = in.u8();
        if (visspot)
            s.visspot = (byte *) (uintptr_t) (s.tilex * MAPSIZE + s.tiley);
        if (s.tilex >= MAPSIZE || s.tiley >= MAPSIZE)
            return false;
    }
    in.check(start);

    // Doors
    word positions[MAXDOORS];
    doorobj_t doors[MAXDOORS];
    memset(doors, 0, sizeof(doors));
    start = in.pos;
    for (word &p : positions)
        p = in.u16();
    in.check(start);
    start = in.pos;
    for (doorobj_t &d : doors)
    {
        d.tilex = in.u8();
        d.tiley = in.u8();
        d.vertical = in.s16() != 0;
        d.lock = in.u8();
        in.skip(1);
        d.action = (doortype) in.s16();
        d.ticcount = in.s16();
    }
    in.check(start);

    // Secret wall
    word wall[5];                               // state, x, y, direction, position
    for (word &w : wall)
    {
        start = in.pos;
        w = in.u16();
        in.check(start);
    }

    const int32_t oldsum = in.s32();
    if (!in.ok || oldsum != in.sum)
        return false;

    byte walltile = 0;
    if (wall[0])
    {
        // The port keeps the texture of a moving wall in a variable and marks both of its tiles
        static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };

        if (wall[1] < 1 || wall[1] > MAPSIZE - 2 || wall[2] < 1 || wall[2] > MAPSIZE - 2 || wall[3] > 3)
            return false;
        walltile = tiles[wall[1]][wall[2]] & 63;
        tiles[wall[1]][wall[2]] = 64;
        tiles[wall[1] + dx[wall[3]]][wall[2] + dy[wall[3]]] = 64;
    }

    const int savedmission = versions[version].levelratios == 20 ? Mission_FromWalls(gs.mapon, &tiles[0][0]) : 0;

    // Write everything in the order of SaveTheGame()
    PUT(tiles, sizeof(tiles));
    for (int x = 0; x < MAPSIZE; x++)
        for (int y = 0; y < MAPSIZE; y++)
        {
            word value = onmap[x][y];

            if (value >= 256)
            {
                size_t i = 1;
                while (i < actors.size() && addresses[i] != value)
                    i++;
                value = i < actors.size() ? (word) (0x8000 | i) : 0;
            }
            PUT(&value, sizeof(value));
        }
    append(out, connect, sizeof(connect));
    append(out, byplayer, sizeof(byplayer));

    objtype end;
    memset(&end, 0, sizeof(end));
    end.active = ac_badobject;
    actors.push_back(end);
    append(out, &actors[0], sizeof(objtype) * actors.size());

    const word numstatics = (word) (laststatic / 8);
    PUT(&numstatics, sizeof(numstatics));
    for (statobj_t &s : statics)
        PUT(&s, sizeof(s));
    PUT(positions, sizeof(positions));
    PUT(doors, sizeof(doors));

    const byte walldir = (byte) wall[3];
    PUT(&wall[0], sizeof(word));
    PUT(&walltile, sizeof(byte));
    PUT(&wall[1], sizeof(word));
    PUT(&wall[2], sizeof(word));
    PUT(&walldir, sizeof(byte));
    PUT(&wall[4], sizeof(word));
    append(out, &checksum, sizeof(checksum));

    const int music = 0;
    append(out, &music, sizeof(music));
    if (savedmission)
    {
        const char tag[4] = { 'M', 'S', 'N', (char) ('0' + savedmission) };     // see Mission_Save()
        append(out, tag, sizeof(tag));
    }
    #undef PUT
    return true;
}

// Imports all saves next to the game data. They go to the same slot, or to the first free one if
// it is taken; nothing is overwritten. A list remembers what was imported before.
// Returns the number of imported saves plus 256 times the number of the ones that did not work.
int Port_ImportSaves (void)
{
    int imported = 0, failed = 0;

    SetupConfigDir();
    BuildDataDirList();

    // Only the ones of the game that this copy plays, the Steam release of Wolfenstein 3D has both.
    const char *const game = Port_FindGame();
    if (game == NULL)
        return 0;

    const std::string dir = std::string(configdir[0] ? configdir : ".") + "/";
    const std::string listpath = dir + "imported.txt";
    std::vector<byte> data, out;
    std::string list, seen;
    if (readfile(listpath.c_str(), data))
        list.assign(data.begin(), data.end());

    for (int i = 0; i < numdatadirs; i++)
        for (char slot = '0'; slot <= '9'; slot++)
        {
            const std::string name = std::string("savegam") + slot + "." + game;
            char *const path = FileCaseExists((std::string(datadirs[i]) + "/" + name).c_str());

            if (path == NULL)
                continue;
            const bool readable = readfile(path, data);
            free(path);
            if (!readable || data.empty())
                continue;

            char id[32];
            snprintf(id, sizeof(id), "%08x %s", (unsigned) SDL_crc32(0, &data[0], data.size()), name.c_str());
            if (list.find(id) != std::string::npos || seen.find(id) != std::string::npos)
                continue;
            seen += std::string(id) + "\n";         // the list of directories can have one twice

            std::string target;
            struct stat statbuf;
            for (char s = slot; target.empty(); s = s == '9' ? '0' : s + 1)
            {
                const std::string t = dir + "savegam" + s + "." + game;

                if (stat(t.c_str(), &statbuf) != 0)
                    target = t;
                else if (s == (slot == '0' ? '9' : slot - 1))
                    break;                  // all ten are taken
            }

            FILE *file = NULL;
            bool ok = false;
            for (size_t version = 0; version < lengthof(versions) && !target.empty() && !ok; version++)
                ok = !strcmp(versions[version].ext, game) && convert(data, (int) version, out);
            ok = ok && (file = fopen(target.c_str(), "wb")) != NULL;
            if (file != NULL)
            {
                ok = fwrite(&out[0], 1, out.size(), file) == out.size();
                if (fclose(file) != 0)
                    ok = false;
                if (!ok)
                    remove(target.c_str());
            }

            printf("%s: %s\n", name.c_str(), ok ? "imported" : "not imported");
            if (ok)
            {
                imported++;
                list += std::string(id) + "\n";
            }
            else
                failed++;
        }

    if (imported)
    {
        FILE *const file = fopen(listpath.c_str(), "wb");
        if (file != NULL)
        {
            fwrite(list.data(), 1, list.size(), file);
            fclose(file);
        }
    }
    return imported + 256 * failed;
}

// The installer for the Steam Deck cannot start this program, so it leaves an empty file for the next start.
void Port_ImportRequested (void)
{
    const char *const base = SDL_GetBasePath();
    const std::string path = std::string(base ? base : "") + "importsaves";

    if (SDL_GetPathInfo(path.c_str(), NULL) && SDL_RemovePath(path.c_str()))
        Port_ImportSaves();
}
