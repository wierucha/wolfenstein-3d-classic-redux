// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// The missions of Spear of Destiny. They share the pictures and sounds of *.SOD, only the maps and the
// walls and sprites differ. The Steam release has all three as *.SD1 to *.SD3 and copies one of them to
// *.SOD before it starts, so *.SOD can be any mission. Here they are switched while the game runs.

#include "wl_def.h"
#include "port.h"
#include <sys/stat.h>

#define MISSIONS 3

int mission = 0;                            // 1 to 3 while Spear of Destiny runs

static char extensions[MISSIONS][5];        // of the maps, empty if the mission is not there
static char graphics[5];                    // of the pictures and sounds

static long filesize (const char *name, const char *ext)
{
    char *const path = DataFilePath(name, ext);
    struct stat statbuf;
    const long size = stat(path, &statbuf) ? -1 : (long) statbuf.st_size;

    free(path);
    return size;
}

// Finds out which mission *.SOD is, by the size of the maps.
static int identify (void)
{
    const long size = filesize("gamemaps.", "sod");

    return size == 135024 ? 2 : size == 148534 ? 3 : 1;
}

// Lists the missions in the directories. Returns the extension of the pictures and sounds, NULL if there is none.
// The mission packs that were sold separately can have files of their own for these.
const char *Mission_Find (int wanted)
{
    BuildDataDirList();

    for (int d = 0; d < numdatadirs; d++)
    {
        static const char *const sets[] = { "sod", "sd1", "sd2", "sd3" };

        for (size_t s = 0; s < lengthof(sets); s++)
        {
            int first = 0;

            memset(extensions, 0, sizeof(extensions));
            datadir = datadirs[d];
            for (int i = 1; i <= MISSIONS; i++)
            {
                char ext[5];

                snprintf(ext, sizeof(ext), "sd%d", i);
                if (DataSetComplete(datadir, ext, sets[s]))
                    strcpy(extensions[i - 1], ext);
            }
            if (DataSetComplete(datadir, "sod", sets[s]) && !extensions[identify() - 1][0])
                strcpy(extensions[identify() - 1], "sod");

            for (int i = MISSIONS; i > 0; i--)
                if (extensions[i - 1][0])
                    first = i;
            if (!first || (wanted && !extensions[wanted - 1][0]))
                continue;

            strcpy(graphics, sets[s]);
            mission = wanted ? wanted : first;
            return graphics;
        }
    }
    mission = 0;
    datadir = NULL;
    return NULL;
}

const char *Mission_Extension (void)
{
    return extensions[mission - 1];
}

const char *Mission_Graphics (void)
{
    return graphics;
}

bool Mission_Available (int number)
{
    return number >= 1 && number <= MISSIONS && extensions[number - 1][0];
}

int Mission_Count (void)
{
    int count = 0;

    for (int i = 1; i <= MISSIONS; i++)
        count += Mission_Available(i);
    return count;
}

const char *Mission_Name (int number)
{
    static const char *const names[MISSIONS] = { "Spear of Destiny", "Return to Danger", "Ultimate Challenge" };

    return names[number - 1];
}

// Loads the maps, walls, sprites and digitized sounds of another mission. No level can go on after this.
void Mission_Switch (int number)
{
    if (number == mission || !Mission_Available(number))
        return;

    mission = number;
    strcpy(extension, extensions[number - 1]);
    CheckDamage(extension, graphext, false);

    SD_UnloadDigi();
    PM_Shutdown();
    PM_Startup();
    SD_ReloadDigi();
    InitDigiMap();
    CA_ReloadMaps();
}

////////////////////////////////////////////////////////////////////
//
// Saved games know their mission from the last four bytes. The ones of the DOS version do not.
//
////////////////////////////////////////////////////////////////////

void Mission_Save (FILE *file)
{
    const char tag[4] = { 'M', 'S', 'N', (char) ('0' + mission) };

    if (mission)
        fwrite(tag, sizeof(tag), 1, file);
}

// Switches to the mission of the saved game. Returns false if it is not there.
bool Mission_Load (FILE *file)
{
    const long position = ftell(file);
    char tag[4] = "";

    if (!mission)
        return true;

    const bool known = !fseek(file, -(long) sizeof(tag), SEEK_END) && fread(tag, sizeof(tag), 1, file) == 1
                       && !memcmp(tag, "MSN", 3);
    fseek(file, position, SEEK_SET);
    if (!known)
        return true;
    if (!Mission_Available(tag[3] - '0'))
        return false;

    Mission_Switch(tag[3] - '0');
    return true;
}

// Finds the mission that has a level with these walls, for the saved games of the DOS version.
// The tiles are in columns. Returns 0 if there is only one mission or no difference.
int Mission_FromWalls (int level, const byte *tiles)
{
    int best = 0, bestmatches = 0;

    if (Mission_Count() < 2)
        return mission;

    for (int m = 1; m <= MISSIONS; m++)
    {
        static word walls[MAPSIZE * MAPSIZE];
        int matches = 0;

        if (!Mission_Available(m) || !CA_ReadWalls(extensions[m - 1], level, walls))
            continue;
        for (int x = 0; x < MAPSIZE; x++)
            for (int y = 0; y < MAPSIZE; y++)
            {
                const word wall = walls[y * MAPSIZE + x];

                if (wall < AREATILE && (wall < 90 || wall > 101) && (tiles[x * MAPSIZE + y] & 63) == (wall & 63))
                    matches++;
            }
        if (matches > bestmatches)
        {
            best = m;
            bestmatches = matches;
        }
    }
    return best;
}

////////////////////////////////////////////////////////////////////
//
// The pictures for the choice of the mission: one of its enemies in front of one of its walls,
// straight from its files.
//
////////////////////////////////////////////////////////////////////

static byte thumbnails[MISSIONS][MISSIONPICH][MISSIONPICW];
static bool thumbnailready[MISSIONS];

static bool readpage (FILE *file, int page, byte *data, size_t size)
{
    uint32_t offset;

    memset(data, 0, size);
    return !fseek(file, 6 + page * 4, SEEK_SET) && fread(&offset, 4, 1, file) == 1 && offset
           && !fseek(file, offset, SEEK_SET) && fread(data, 1, size, file) > 0;
}

static void makethumbnail (int number)
{
    static const struct { int wall, enemy; } motifs[MISSIONS] =
    {
        { 4, SPR_TRANS_W1 }, { 28, SPR_ANGEL_W1 }, { 8, SPR_UBER_W1 }
    };
    byte (*const picture)[MISSIONPICW] = thumbnails[number - 1];
    static byte page[4096 + 4];
    static int sprite[64][64];
    word header[3];
    char *const path = DataFilePath("vswap.", extensions[number - 1]);
    FILE *const file = fopen(path, "rb");

    free(path);
    thumbnailready[number - 1] = true;
    if (file == NULL)
        return;

    // The wall at half its size
    if (fread(header, sizeof(header), 1, file) == 1 && readpage(file, motifs[number - 1].wall, page, 4096))
        for (int y = 0; y < MISSIONPICH; y++)
            for (int x = 0; x < MISSIONPICW; x++)
                picture[y][x] = page[(x * 2 & 63) * 64 + (y * 2 & 63)];

    // The enemy, columns of posts as in the original
    const int physical = gamelayout->sprmap[motifs[number - 1].enemy];
    if (physical >= 0 && readpage(file, header[1] + physical, page, 4096))
    {
        const word *const shape = (const word *) (const void *) page;
        const int left = shape[0], right = shape[1];

        memset(sprite, -1, sizeof(sprite));
        for (int x = left; x <= right && x < 64; x++)
            for (unsigned p = shape[2 + x - left]; p + 6 <= 4096; p += 6)
            {
                const word *const post = (const word *) (const void *) (page + p);

                if (!post[0])
                    break;
                for (int y = post[2] / 2; y < post[0] / 2 && y < 64; y++)
                    sprite[y][x] = page[(word) (post[1] + y) & 4095];
            }

        // Feet on the bottom, five eighths of the size
        for (int y = 0; y < MISSIONPICH; y++)
            for (int x = 0; x < MISSIONPICW; x++)
            {
                const int sx = 32 + (x - MISSIONPICW / 2) * 8 / 5, sy = 63 - (MISSIONPICH - 1 - y) * 8 / 5;

                if (sx >= 0 && sx < 64 && sy >= 0 && sprite[sy][sx] >= 0)
                    picture[y][x] = (byte) sprite[sy][sx];
            }
    }
    fclose(file);
}

void Mission_DrawPicture (int number, int left, int top)
{
    if (!thumbnailready[number - 1])
        makethumbnail(number);

    for (int y = 0; y < MISSIONPICH; y++)
        for (int x = 0; x < MISSIONPICW; x++)
            VWB_Bar(left + x, top + y, 1, 1, thumbnails[number - 1][y][x]);
}
