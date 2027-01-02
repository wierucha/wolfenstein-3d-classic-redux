// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Looks for DOS game files that are cut off or empty, like from an interrupted download or an old disk. The game itself
// trusts its files and would just crash.

#include "wl_def.h"

#include <string>
#include <vector>

typedef std::vector<byte> bytes_t;

static bool load (const char *name, const char *ext, bytes_t *out)
{
    char *const path = DataFilePath (name, ext);
    size_t size = 0;
    byte *const data = (byte *) SDL_LoadFile (path, &size);

    free (path);
    if (data == NULL)
        return false;
    out->assign (data, data + size);
    SDL_free (data);
    return true;
}

static uint32_t little (const bytes_t &data, size_t position, int length)
{
    uint32_t value = 0;

    if (position + length > data.size ())
        return 0;
    for (int i = length; i-- > 0;)
        value = value << 8 | data[position + i];
    return value;
}

// A download that was not finished can have the right size, but only zeros from some place on. The original files have less
// than 400 of them at the end.
static bool hollow (const bytes_t &data)
{
    if (data.size () < 1024)
        return false;
    for (size_t i = data.size () - 1024; i < data.size (); i++)
        if (data[i])
            return false;
    return true;
}

// Every picture is inside the file.
static bool graphics (const char *ext, const char **bad)
{
    bytes_t head, dict, graph;

    if (!load (*bad = "vgadict.", ext, &dict) || dict.size () < 255 * 4 || little (dict, 254 * 4, 4) == 0)     // the first node
        return false;
    if (!load (*bad = "vgahead.", ext, &head) || head.size () < 6 || head.size () % 3)
        return false;
    if (!load (*bad = "vgagraph.", ext, &graph))
        return false;

    uint32_t last = 0;
    for (size_t i = 0; i < head.size (); i += 3)
    {
        const uint32_t start = little (head, i, 3);

        if (start == 0xffffff)              // not in this version
            continue;
        if (start < last)
        {
            *bad = "vgahead.";
            return false;
        }
        if (start > graph.size ())
            return false;
        last = start;
    }
    if (hollow (graph))
        return false;
    return true;
}

static bool sounds (const char *ext, const char **bad)
{
    bytes_t head, audio;

    if (!load (*bad = "audiohed.", ext, &head) || head.size () < 8 || head.size () % 4)
        return false;
    if (!load (*bad = "audiot.", ext, &audio))
        return false;
    for (size_t i = 0; i < head.size (); i += 4)
        if (little (head, i, 4) > audio.size () || (i && little (head, i, 4) < little (head, i - 4, 4)))
        {
            // The last offset is the length of the other file
            *bad = little (head, i, 4) > audio.size () ? "audiot." : "audiohed.";
            return false;
        }
    if (little (head, head.size () - 4, 4) != audio.size ())
    {
        *bad = "audiohed.";                 // the last offset is the size of the other file
        return false;
    }
    return !hollow (audio);
}

static bool mapfile (const bytes_t &head, const bytes_t &maps, bool *incomplete)
{
    int count = 0;
    uint32_t last = 0;

    for (size_t i = 2; i + 4 <= head.size () && i < 2 + NUMMAPS * 4; i += 4)
    {
        const uint32_t start = little (head, i, 4);

        if (start == 0 || start >= 0x80000000)
            continue;
        if (start + 38 > maps.size () || little (maps, start + 18, 2) != MAPSIZE || little (maps, start + 20, 2) != MAPSIZE)
            return false;
        for (int plane = 0; plane < MAPPLANES; plane++)
        {
            const uint32_t from = little (maps, start + 4 * plane, 4), length = little (maps, start + 12 + 2 * plane, 2);

            if (length < 4 || from > maps.size () || from + length > maps.size () || little (maps, from, 2) == 0)
                return false;
        }
        count++;
        last = SDL_max (last, start);
    }
    // The last level is always at the end of the file, only a few letters come after it. It is missing in a list that was cut off.
    for (size_t after = 42; after <= 44; after += 2)
        if (count && maps.size () > after && last < maps.size () - after && little (maps, maps.size () - after + 18, 4) == (MAPSIZE | MAPSIZE << 16))
            *incomplete = true;
    return count > 0 && !*incomplete;
}

// The sets from the developers have two files, but the offsets fit only one of them.
static bool levels (const char *ext, const char **bad)
{
    bytes_t head, maps;
    bool incomplete = false;

    if (!load (*bad = "maphead.", ext, &head) || head.size () < 6)
        return false;
    if (load ("maptemp.", ext, &maps) && !hollow (maps) && mapfile (head, maps, &incomplete))
        return true;
    if (!incomplete)
        *bad = "maptemp.";
    if (!load ("gamemaps.", ext, &maps))
        return false;
    incomplete = false;
    if (!hollow (maps) && mapfile (head, maps, &incomplete))
        return true;
    *bad = incomplete ? "maphead." : "gamemaps.";
    return false;
}

static bool pages (const char *ext, const char **bad)
{
    bytes_t file;

    if (!load (*bad = "vswap.", ext, &file) || file.size () < 6 || hollow (file))
        return false;

    const size_t count = little (file, 0, 2), sprites = little (file, 2, 2), digi = little (file, 4, 2);
    if (count == 0 || sprites > digi || digi > count || 6 + count * 6 > file.size ())
        return false;
    for (size_t i = 0; i < count; i++)
    {
        const uint32_t start = little (file, 6 + 4 * i, 4), length = little (file, 6 + 4 * count + 2 * i, 2);

        if (start && (start > file.size () || start + length > file.size ()))
            return false;
    }
    return true;
}

// The last offset is the size of the other file
static bool wholehead (const char *headname, const char *dataname, const char *ext)
{
    bytes_t head, data;
    uint32_t last = 0;

    if (!load (headname, ext, &head) || !load (dataname, ext, &data))
        return true;
    for (size_t i = 0; i + 3 <= head.size (); i += 3)
        if (little (head, i, 3) != 0xffffff)
            last = little (head, i, 3);
    return last == data.size ();
}

// Returns the name of the first file in datadir that is damaged, like "VSWAP.WL6", or NULL. The version is unknown if the
// other checks were good, but the number of pictures is wrong. The list can be cut off then.
const char *DamagedFile (const char *ext, const char *graphext, bool unknown)
{
    static char name[20];
    const char *bad, *which = ext;

    if (pages (ext, &bad) && levels (ext, &bad))
    {
        which = graphext;
        if (graphics (graphext, &bad) && sounds (graphext, &bad))
        {
            if (!unknown)
                return NULL;
            if (wholehead (bad = "vgahead.", "vgagraph.", graphext))
                return NULL;
        }
    }
    snprintf (name, sizeof(name), "%s%s", bad, which);
    return SDL_strupr (name);
}

void CheckDamage (const char *ext, const char *graphext, bool unknown)
{
    const char *const file = DamagedFile (ext, graphext, unknown);

    if (file != NULL)
        Quit ("This copy of the game is damaged or incomplete (%s).\n\n"
              "If you have the game on Steam, open its Properties, go to Installed Files, and select "
              "Verify integrity of game files. Otherwise, copy the game files again from the original.", file);
}
