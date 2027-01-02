// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Finds the games in a folder for the setup and copies the files that are needed. The setup only shows the list,
// so nobody has to know which files belong to which version.

#include "wl_def.h"
#include "burger.h"
#include "port.h"
#include "triad.h"
#include "unpack.h"

#include <algorithm>
#include <set>
#include <string>
#include <vector>

struct found_t
{
    std::string title;          // of the icon and the folder
    std::string label;          // for the list
    std::string kind;           // extension of the files, "mac", "snes", "triad" or "disk"
    std::string source;         // folder, or the file itself
    std::string folder;         // last part of the path
    std::string version;
    std::string identity;       // the same game twice is only shown once
    bool saves;                 // of the DOS version
};

static std::vector<found_t> games;
static int folders;
static bool unknown;            // a version that does not work was there
static bool damaged;            // files of a game were cut off or empty
static std::string musicdisc;   // image of the 3DO version, its music is for the Macintosh version
static Uint64 deadline;

static bool endswith (const std::string &name, const char *end)
{
    const size_t length = strlen (end);

    return name.size () >= length && !SDL_strcasecmp (name.c_str () + name.size () - length, end);
}

static std::string lastpart (std::string path)
{
    while (path.size () > 1 && strchr ("/\\", path[path.size () - 1]))
        path.erase (path.size () - 1);

    const size_t slash = path.find_last_of ("/\\");
    return slash == std::string::npos ? path : path.substr (slash + 1);
}

static bool hasfile (const std::string &dir, const std::string &name)
{
    char *const path = FileCaseExists ((dir + "/" + name).c_str ());

    free (path);
    return path != NULL;
}

static void add (const std::string &title, const std::string &label, const std::string &kind, const std::string &source,
                 const std::string &version = "", const std::string &identity = "", bool saves = false)
{
    const found_t game = { title, label, kind, source, lastpart (source), version, identity, saves };

    for (size_t i = 0; i < games.size (); i++)
        if (!identity.empty () && games[i].identity == identity && games[i].label == label)
            return;
    games.push_back (game);
}

// The sizes tell the releases of the same version apart well enough.
static std::string identify (const std::string &dir, const std::string &ext)
{
    static const char *const names[] = { "vswap.", "gamemaps.", "maptemp.", "vgagraph.", "audiot." };
    std::string out = ext;

    for (size_t i = 0; i < lengthof(names); i++)
    {
        char *const path = FileCaseExists ((dir + "/" + names[i] + ext).c_str ());
        SDL_PathInfo info;

        out += " " + (path && SDL_GetPathInfo (path, &info) ? std::to_string (info.size) : std::string ("-"));
        free (path);
    }
    return out;
}

static void lookfordos (const std::string &dir)
{
    static const char *const names[] = { "wl6", "wl3", "wl1", "sdm" };
    gamelayout_t layout;

    for (size_t i = 0; i < lengthof(names); i++)
    {
        const std::string ext = names[i];

        datadir = datadirs[0];
        mission = 0;
        if (!DataSetComplete (dir.c_str (), names[i], names[i]))
            continue;
        if (DamagedFile (names[i], names[i], false) != NULL)
        {
            damaged = true;
            continue;
        }
        if (!KnownDataVersion (names[i], &layout))
        {
            if (DamagedFile (names[i], names[i], true) != NULL)
                damaged = true;
            else
                unknown = true;
            continue;
        }

        const std::string desc = layout.desc, identity = identify (dir, ext);
        const size_t v = desc.find (" v1.");
        std::string version = v == std::string::npos ? "" : desc.substr (v + 2, 3);
        const bool saves = hasfile (dir, "savegam0." + ext) || hasfile (dir, "savegam1." + ext);
        const size_t date = desc.find ("prototype of ");

        if (layout.pc98)
            add ("Wolfenstein 3D PC-98", "Wolfenstein 3D for the PC-98, Japanese", ext, dir, "", identity);
        else if (layout.rott && date != std::string::npos)
            add ("Rise of the Triad Prototype", "Rise of the Triad, early version of " + desc.substr (date + 13), ext, dir, "September 1993", identity);
        else if (date != std::string::npos)
        {
            const std::string day = desc.substr (date + 13);
            add ("Wolfenstein 3D Prototype", "Wolfenstein 3D, early version of " + day, ext, dir, day.substr (0, day.find (',')), identity);
        }
        else if (ext == "sdm")
            add ("Spear of Destiny Demo", "Spear of Destiny demo, two floors", ext, dir, "", identity);
        else if (!hasfile (dir, "gamemaps." + ext) && ext != "wl1")
            add ("Wolfenstein 3D Prototype", "Wolfenstein 3D, early version of May 30, 1992", ext, dir, "May 30", identity);
        else
        {
            const char *const which = ext == "wl6" ? ", all six episodes" : ext == "wl3" ? ", three episodes" : " shareware, first episode";

            // Version 1.2 has the same files in the same order as 1.1.
            add (ext == "wl6" ? "Wolfenstein 3D" : ext == "wl3" ? "Wolfenstein 3D Three Episodes" : "Wolfenstein 3D Shareware",
                 std::string ("Wolfenstein 3D") + which + (version == "1.1" ? ", version 1.1 or 1.2" : version.empty () ? "" : ", version " + version),
                 ext, dir, version, identity, saves);
        }
    }

    datadir = datadirs[0];
    if (Mission_Find (0) != NULL)
    {
        const std::string ext = Mission_Extension ();
        const bool complete = Mission_Count () > 1, saves = hasfile (dir, "savegam0.sod") || hasfile (dir, "savegam1.sod");
        const char *const name = Mission_Name (mission);

        if (DamagedFile (ext.c_str (), Mission_Find (0), false) != NULL)
            damaged = true;
        else if (!KnownDataVersion ("sod", &layout))
        {
            if (DamagedFile (ext.c_str (), Mission_Find (0), true) != NULL)
                damaged = true;
            else
                unknown = true;
        }
        else if (layout.sodbeta)
            add (std::string ("Spear of Destiny Beta ") + (layout.sodbeta == 1 ? "1" : "2"),
                 std::string ("Spear of Destiny, early version of ") + (layout.sodbeta == 1 ? "July 31, 1992" : "August 19, 1992"), "sod", dir, "", identify (dir, ext));
        else
            add (mission == 1 ? "Spear of Destiny" : std::string ("Spear of Destiny ") + name,
                 complete ? "Spear of Destiny with the mission packs" : mission == 1 ? "Spear of Destiny" : std::string ("Spear of Destiny mission pack, ") + name,
                 "sod", dir, "", identify (dir, ext), saves);
    }
    mission = 0;
}

static SDL_EnumerationResult SDLCALL collect (void *userdata, const char *, const char *name)
{
    static_cast<std::vector<std::string> *> (userdata)->push_back (name);
    return SDL_ENUM_CONTINUE;
}

static bool contains (const std::string &name, const char *part)
{
    return SDL_strcasestr (name.c_str (), part) != NULL;
}

static void look (const std::string &dir, int depth)
{
    std::vector<std::string> names, inside;
    bool dos = false, triad = false, mac = false, disks = false;

    if (++folders > 5000 || SDL_GetTicks () > deadline)
        return;
    SDL_EnumerateDirectory (dir.c_str (), collect, &names);
    std::sort (names.begin (), names.end ());

    numdatadirs = 1;
    datadirs[0] = dir.c_str ();
    for (size_t i = 0; i < names.size (); i++)
    {
        const std::string path = dir + "/" + names[i];
        SDL_PathInfo info;

        if (!SDL_GetPathInfo (path.c_str (), &info))
            continue;
        if (info.type == SDL_PATHTYPE_DIRECTORY)
        {
            if (names[i][0] != '.' && names[i][0] != '$' && SDL_strcasecmp (names[i].c_str (), "Windows"))
                inside.push_back (path);
            continue;
        }
        dos |= contains (names[i], "vswap.");
        triad |= !SDL_strcasecmp (names[i].c_str (), "rott.wad");
        mac |= contains (names[i], "wolfenstein") || endswith (names[i], ".rsrc");
        disks |= Unpack_IsDisk (names[i].c_str ()) && info.size > 100000;

        if (musicdisc.empty () && MacMusic_IsDisc (path.c_str ()))
            musicdisc = path;
        if (info.size == 1 << 20 || info.size == (1 << 20) + 512)
            if (const int release = Snes_Release (path.c_str ()))
                add (release == 1 ? "Wolfenstein 3D SNES Beta" : release == 2 ? "Wolfenstein 3D SNES" : "Wolfenstein 3D SNES Japan",
                     release == 1 ? "Wolfenstein 3D for the Super Nintendo, uncensored beta" : release == 2 ? "Wolfenstein 3D for the Super Nintendo"
                     : "Wolfenstein 3D for the Super Nintendo, Japanese", "snes", path, "", std::to_string (release));
    }

    if (dos)
        lookfordos (dir);
    if (triad && Triad_Find ())
        add ("Rise of the Triad Prototype", "Rise of the Triad, early version of November 1993", "triad", dir, "November 1993");
    if (mac && Mac_Find (dir.c_str ()))
    {
        const std::vector<std::string> files = Mac_Files ();

        // Its parts can be in other folders, but the program has to be here.
        if (files[0].compare (0, dir.size () + 1, dir + "/") == 0 && files[0].find_first_of ("/\\", dir.size () + 1) == std::string::npos)
        {
            add ("Wolfenstein 3D Macintosh", files.size () > 1 ? "Wolfenstein 3D for the Macintosh" : "Wolfenstein 3D for the Macintosh, First Encounter", "mac",
                 dir, files.size () > 1 ? "" : "First Encounter", files.size () > 1 ? "all" : "first");
            disks = false;
        }
    }
    if (disks)
        if (const char *const game = Unpack_Folder (dir.c_str (), NULL))
        {
            if (!strcmp (game, "pc98"))
                add ("Wolfenstein 3D PC-98", "Wolfenstein 3D for the PC-98, Japanese", "disk", dir, "", "disk");
            else
                add ("Wolfenstein 3D Macintosh", game[3] ? "Wolfenstein 3D for the Macintosh, First Encounter" : "Wolfenstein 3D for the Macintosh", "disk",
                     dir, game[3] ? "First Encounter" : "", game);
        }

    if (depth > 0)
        for (size_t i = 0; i < inside.size (); i++)
            look (inside[i], depth - 1);
}

// Writes the list as an INI file for the setup. Returns the number of games.
int Finder_Find (const char *folder, const char *listfile)
{
    std::set<std::string> titles;
    std::string text, dir = folder;

    while (dir.size () > 1 && strchr ("/\\", dir[dir.size () - 1]))
        dir.erase (dir.size () - 1);
    if (dir.size () == 2 && dir[1] == ':')
        dir += "/.";                                // a whole drive
    deadline = SDL_GetTicks () + 60000;
    look (dir, 6);

    // The unpacked files are better than the disks that they came from.
    for (size_t i = games.size (); i-- > 0; )
        for (size_t j = 0; j < games.size () && games[i].kind == "disk"; j++)
            if (games[j].kind != "disk" && games[j].label == games[i].label)
            {
                games.erase (games.begin () + i);
                break;
            }
    if (games.size () > 99)
        games.resize (99);

#ifdef _WIN32
    std::replace (musicdisc.begin (), musicdisc.end (), '/', '\\');
#endif
    text = "[list]\r\ncount=" + std::to_string (games.size ()) + "\r\nunknown=" + (unknown ? "1" : "0") + "\r\ndamaged=" + (damaged ? "1" : "0") + "\r\ndisc=" + musicdisc + "\r\n";
    for (size_t i = 0; i < games.size (); i++)
    {
        found_t &game = games[i];
        int same = 0;

        // Two versions of the same game need different icons.
        for (size_t j = 0; j < games.size (); j++)
            same += games[j].title == game.title;
        std::string title = game.title;
        const bool prototype = title.find ("Prototype") != std::string::npos;
        if (!game.version.empty () && (prototype || (same > 1 && titles.count (title))))
            title += " " + game.version;
        for (int number = 2; titles.count (title); number++)
            title = game.title + " " + std::to_string (number);
        titles.insert (title);

        std::string source = game.source, label = game.label;
#ifdef _WIN32
        std::replace (source.begin (), source.end (), '/', '\\');
#endif
        if (games.size () > 1)
            label += "  (" + game.folder + ")";
        text += "[" + std::to_string (i) + "]\r\ntitle=" + title + "\r\nlabel=" + label + "\r\nkind=" + game.kind + "\r\nsource=" + source
                + "\r\nsaves=" + (game.saves ? "1" : "0") + "\r\n";
    }

#ifndef _WIN32
    return SDL_SaveFile (listfile, text.data (), text.size ()) ? (int) games.size () : -1;
#else
    // Windows reads names in other languages only from files with two bytes for each character.
    char *const wide = SDL_iconv_string ("UTF-16LE", "UTF-8", ("\xef\xbb\xbf" + text).c_str (), text.size () + 3);
    size_t length = 0;
    while (wide && (wide[length] || wide[length + 1]))
        length += 2;
    const bool ok = wide && SDL_SaveFile (listfile, wide, length);
    SDL_free (wide);
    return ok ? (int) games.size () : -1;
#endif
}

static bool copyfile (const std::string &from, const std::string &to)
{
    size_t size = 0;
    void *const data = SDL_LoadFile (from.c_str (), &size);     // no write protection from a disc this way
    const bool ok = data && SDL_SaveFile (to.c_str (), data, size);

    SDL_free (data);
    return ok;
}

// Copies the files of a game from the list. Returns 0 if everything is there.
int Finder_Copy (const char *kind, const char *source, const char *target)
{
    std::string from = source;
    const std::string to = target;
    std::vector<std::string> names;

#ifdef _WIN32
    std::replace (from.begin (), from.end (), '\\', '/');
#endif
    SDL_CreateDirectory (target);
    if (!strcmp (kind, "disk"))
        return Unpack_Folder (from.c_str (), target) ? 0 : 1;
    if (!strcmp (kind, "snes"))
        return copyfile (from, to + "/" + lastpart (from)) ? 0 : 1;
    if (!strcmp (kind, "mac"))
    {
        if (!Mac_Find (from.c_str ()))
            return 1;
        const std::vector<std::string> files = Mac_Files ();
        for (size_t i = 0; i < files.size (); i++)
        {
            const std::string folder = i ? to + "/Levels" : to;
            SDL_CreateDirectory (folder.c_str ());
            if (!copyfile (files[i], folder + "/" + lastpart (files[i])))
                return 1;
        }
        return 0;
    }

    static const char *const needed[] = { "vswap", "gamemaps", "maptemp", "maphead", "mapthead", "vgahead", "vgagraph", "vgadict", "audiohed", "audiot",
                                          "audiodct", "helpart", "orderart", "wolfart", "demo0", "demo1", "demo2", "demo3", "98head", "98graph", "98dict" };
    static const char *const programs[] = { "wolf3d.exe", "wolf1v.exe", "spear.exe", "sod.exe", "wolf98.exe", "rott.exe" };   // with the startup screens
    static const char *const triad[] = { ".rot", ".dat", ".wad", ".lbm" };
    int copied = 0;

    SDL_EnumerateDirectory (from.c_str (), collect, &names);
    for (size_t i = 0; i < names.size (); i++)
    {
        const size_t dot = names[i].rfind ('.');
        const std::string base = names[i].substr (0, dot), ext = dot == std::string::npos ? "" : names[i].substr (dot + 1);
        bool wanted = false;

        if (!strcmp (kind, "triad"))
            for (size_t j = 0; j < lengthof(triad); j++)
                wanted |= endswith (names[i], triad[j]);
        else if (!SDL_strcasecmp (ext.c_str (), kind) || (!strcmp (kind, "sod") && ext.size () == 3 && !SDL_strncasecmp (ext.c_str (), "sd", 2)
                 && ext[2] >= '1' && ext[2] <= '3'))
            for (size_t j = 0; j < lengthof(needed); j++)
                wanted |= !SDL_strcasecmp (base.c_str (), needed[j]);
        for (size_t j = 0; j < lengthof(programs); j++)
            wanted |= !SDL_strcasecmp (names[i].c_str (), programs[j]);
        if (!wanted)
            continue;
        if (!copyfile (from + "/" + names[i], to + "/" + names[i]))
            return 1;
        copied++;
    }
    return copied ? 0 : 1;
}

// Copies the music of the 3DO version and switches it on. Returns 0 if everything is there.
int Finder_CopyMusic (const char *image, const char *target)
{
    if (!MacMusic_CopySongs (image, target))
        return 1;
    Port_ReadSettings ();                               // makes the file if there is none
    Port_SaveSetting ("cdmusic", 1);
    return 0;
}
