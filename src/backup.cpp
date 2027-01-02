// The setup can put another version of the game in the place of the one in Steam. The files of the Steam version
// go to one archive first, and the uninstaller brings them back. It is a normal ZIP file without compression.

#include <string.h>
#include <string>
#include <vector>
#include <algorithm>
#include <sys/stat.h>
#include <SDL3/SDL.h>
#include "backup.h"

#ifdef _WIN32
#include <windows.h>
#define BADLETTERS  ":\\"
#else
#define BADLETTERS  ""              // normal letters in names on Linux
#endif

struct entry_t
{
    std::string name;               // from the folder of the game on, with /
    Uint32 crc, size, offset;
    Uint16 date, time;
};

static void put (std::string *out, Uint32 value, int bytes)
{
    for (int i = 0; i < bytes; i++)
        *out += (char) (value >> 8 * i);
}

static Uint32 get (const byte_t *data, int bytes)
{
    Uint32 value = 0;

    for (int i = 0; i < bytes; i++)
        value |= (Uint32) data[i] << 8 * i;
    return value;
}

static bool samename (const std::string &a, const char *b)
{
    return !SDL_strcasecmp (a.c_str (), b);
}

static bool begins (const std::string &name, const char *text)
{
    return !SDL_strncasecmp (name.c_str (), text, strlen (text));
}

static bool ends (const std::string &name, const char *text)
{
    const size_t length = strlen (text);

    return name.size () >= length && samename (name.substr (name.size () - length), text);
}

// Files from a CD are often write-protected, they could not be removed or written then.
static void unprotect (const std::string &path)
{
#ifdef _WIN32
    void *const wide = SDL_iconv_string ("UTF-16LE", "UTF-8", path.c_str (), path.size () + 1);

    if (wide != NULL)
        SetFileAttributesW ((const wchar_t *) wide, FILE_ATTRIBUTE_NORMAL);
    SDL_free (wide);
#else
    struct stat info;

    if (stat (path.c_str (), &info) == 0 && !(info.st_mode & S_IWUSR))
        chmod (path.c_str (), info.st_mode | S_IWUSR);
#endif
}

static SDL_EnumerationResult SDLCALL collect (void *userdata, const char *, const char *name)
{
    static_cast<std::vector<std::string> *> (userdata)->push_back (name);
    return SDL_ENUM_CONTINUE;
}

// Our own files in the folder of the program, and the copies of the originals that we made there
static bool ours (const std::string &name)
{
    return begins (name, "wolf3dport") || samename (name, "dosbox-original.exe") || samename (name, "Launcher-original.exe") || samename (name, "wolf3d.ini")
           || samename (name, "game") || samename (name, "saves") || begins (name, "saves of ") || samename (name, "Music") || samename (name, "importsaves")
           || samename (name, "launcher_settings.cfg.bak") || samename (name, "launcher_settings.tmp") || (begins (name, "WSHOT") && ends (name, ".BMP"));
}

// All files in this folder of the game, program is the folder of the program
static void look (const std::string &root, const std::string &dir, const char *program, std::vector<std::string> *files)
{
    std::vector<std::string> names;

    SDL_EnumerateDirectory ((dir.empty () ? root : root + "/" + dir).c_str (), collect, &names);
    std::sort (names.begin (), names.end ());
    for (size_t i = 0; i < names.size (); i++)
    {
        const std::string name = dir.empty () ? names[i] : dir + "/" + names[i];
        SDL_PathInfo info;

        if (dir.empty () && (begins (name, "Steam version backup.zip") || begins (name, "Old Steam version backup.zip") || begins (name, "wolf3dport")))
            continue;
        if ((samename (dir, program) && ours (names[i])) || !SDL_GetPathInfo ((root + "/" + name).c_str (), &info))
            continue;
        if (info.type == SDL_PATHTYPE_DIRECTORY)
            look (root, name, program, files);
        else if (info.type == SDL_PATHTYPE_FILE)
            files->push_back (name);
    }
}

// Steam copies the saved games of the DOS version to its cloud, for Spear of Destiny the settings too. If they were gone here,
// they would be deleted there as well. The others are started or read by Steam.
static bool stays (const std::string &path, const char *program)
{
    return begins (path.substr (path.rfind ('/') + 1), "savegam") || samename (path, "DOSBox/Launcher.exe") || samename (path, "DOSBox/launcher_settings.cfg")
           || (samename (program, "base") && (samename (path, "base/dosbox.exe") || samename (path, "base/CONFIG.SOD")));
}

// Files that can be newer than the ones in the archive
static bool newer (const std::string &path)
{
    const std::string name = path.substr (path.rfind ('/') + 1);

    return begins (name, "savegam") || begins (name, "config.") || ends (name, ".vdf");
}

static bool readlist (SDL_IOStream *file, std::vector<entry_t> *entries)
{
    byte_t end[22], head[46];
    const Sint64 size = SDL_GetIOSize (file);

    if (size < 22 || SDL_SeekIO (file, size - 22, SDL_IO_SEEK_SET) < 0 || SDL_ReadIO (file, end, 22) != 22 || get (end, 4) != 0x06054b50)
        return false;
    if (SDL_SeekIO (file, get (end + 16, 4), SDL_IO_SEEK_SET) < 0)
        return false;
    for (Uint32 left = get (end + 10, 2); left > 0; left--)
    {
        entry_t entry;

        if (SDL_ReadIO (file, head, 46) != 46 || get (head, 4) != 0x02014b50 || get (head + 10, 2) != 0)
            return false;
        entry.time = (Uint16) get (head + 12, 2);
        entry.date = (Uint16) get (head + 14, 2);
        entry.crc = get (head + 16, 4);
        entry.size = get (head + 24, 4);
        entry.offset = get (head + 42, 4);
        entry.name.resize (get (head + 28, 2));
        if (entry.name.empty () || SDL_ReadIO (file, &entry.name[0], entry.name.size ()) != entry.name.size ())
            return false;
        // Never outside of the folder
        if (entry.name[0] == '/' || ("/" + entry.name + "/").find ("/../") != std::string::npos || entry.name.find_first_of (BADLETTERS) != std::string::npos)
            return false;
        entries->push_back (entry);
    }
    return true;
}

static bool readentry (SDL_IOStream *file, const entry_t &entry, std::string *data)
{
    byte_t head[30];

    if (SDL_SeekIO (file, entry.offset, SDL_IO_SEEK_SET) < 0 || SDL_ReadIO (file, head, 30) != 30 || get (head, 4) != 0x04034b50
        || SDL_SeekIO (file, get (head + 26, 2) + get (head + 28, 2), SDL_IO_SEEK_CUR) < 0)
        return false;
    data->resize (entry.size);
    return (!entry.size || SDL_ReadIO (file, &(*data)[0], entry.size) == entry.size) && SDL_crc32 (0, data->data (), entry.size) == entry.crc;
}

// Is everything in the archive that has to be there, and can it be read?
static bool check (const char *archive, size_t number)
{
    std::vector<entry_t> entries;
    std::string data;
    SDL_IOStream *const file = SDL_IOFromFile (archive, "rb");
    bool ok = file && readlist (file, &entries) && entries.size () == number;

    for (size_t i = 0; ok && i < entries.size (); i++)
        ok = readentry (file, entries[i], &data);
    if (file)
        SDL_CloseIO (file);
    return ok;
}

// Packs the whole folder of the Steam version and our saves and settings for it, then removes everything that Steam does not
// need. The folder of the program is DOSBox or base, both of them stay. Nothing is removed if anything goes wrong. Returns 0 if it worked.
int Backup_Pack (const char *folder, const char *program, const char *archive)
{
    const std::string root = folder, temp = std::string (archive) + ".tmp";
    std::vector<std::string> files, own;
    std::vector<entry_t> entries;
    std::string list;
    Uint32 position = 0;

    look (root, "", program, &files);
    if (files.empty () || files.size () > 60000)
        return 1;
    const size_t original = files.size ();
    look (root, std::string (program) + "/saves", program, &own);
    own.push_back (std::string (program) + "/wolf3d.ini");
    for (size_t i = 0; i < own.size (); i++)
    {
        SDL_PathInfo info;
        if (SDL_GetPathInfo ((root + "/" + own[i]).c_str (), &info) && info.type == SDL_PATHTYPE_FILE)
            files.push_back (own[i]);
    }

    SDL_IOStream *const out = SDL_IOFromFile (temp.c_str (), "wb");
    bool ok = out != NULL;
    for (size_t i = 0; ok && i < files.size (); i++)
    {
        std::string path = root + "/" + files[i], head;
        size_t size = 0;
        SDL_PathInfo info;
        SDL_DateTime when;

        // The one that Steam came with
        if (ends (path, "/launcher_settings.cfg") && SDL_GetPathInfo ((path + ".bak").c_str (), NULL))
            path += ".bak";
        if (samename (files[i], "base/dosbox.exe") && SDL_GetPathInfo ((root + "/base/dosbox-original.exe").c_str (), NULL))
            path = root + "/base/dosbox-original.exe";
        if (samename (files[i], "DOSBox/Launcher.exe") && SDL_GetPathInfo ((root + "/DOSBox/Launcher-original.exe").c_str (), NULL))
            path = root + "/DOSBox/Launcher-original.exe";
        void *const data = SDL_LoadFile (path.c_str (), &size);
        entry_t entry = { files[i], 0, (Uint32) size, position, 33, 0 };

        ok = data && (Uint64) position + size < 0x70000000;
        if (ok)
        {
            entry.crc = SDL_crc32 (0, data, size);
            if (SDL_GetPathInfo (path.c_str (), &info) && SDL_TimeToDateTime (info.modify_time, &when, true) && when.year >= 1980)
            {
                entry.date = (Uint16) ((when.year - 1980) << 9 | when.month << 5 | when.day);
                entry.time = (Uint16) (when.hour << 11 | when.minute << 5 | when.second / 2);
            }
            for (int central = 0; central < 2; central++)
            {
                std::string &text = central ? list : head;

                put (&text, central ? 0x02014b50 : 0x04034b50, 4);
                if (central)
                    put (&text, 20, 2);
                put (&text, 20, 2);
                put (&text, 0x800, 2);              // the names are UTF-8
                put (&text, 0, 2);
                put (&text, entry.time, 2);
                put (&text, entry.date, 2);
                put (&text, entry.crc, 4);
                put (&text, entry.size, 4);
                put (&text, entry.size, 4);
                put (&text, (Uint32) entry.name.size (), 2);
                put (&text, 0, 2);
                if (central)
                {
                    put (&text, 0, 2);
                    put (&text, 0, 4);
                    put (&text, 0, 4);
                    put (&text, entry.offset, 4);
                }
                text += entry.name;
            }
            ok = SDL_WriteIO (out, head.data (), head.size ()) == head.size () && SDL_WriteIO (out, data, size) == size;
            position += (Uint32) (head.size () + size);
            entries.push_back (entry);
        }
        SDL_free (data);
    }
    if (ok)
    {
        std::string end;

        put (&end, 0x06054b50, 4);
        put (&end, 0, 4);
        put (&end, (Uint32) entries.size (), 2);
        put (&end, (Uint32) entries.size (), 2);
        put (&end, (Uint32) list.size (), 4);
        put (&end, position, 4);
        put (&end, 0, 2);
        list += end;
        ok = SDL_WriteIO (out, list.data (), list.size ()) == list.size ();
    }
    if (out)
        ok = SDL_CloseIO (out) && ok;
    if (!ok || !check (temp.c_str (), files.size ()) || !SDL_RenamePath (temp.c_str (), archive))
    {
        SDL_RemovePath (temp.c_str ());
        return 1;
    }

    for (size_t i = 0; i < files.size (); i++)
        if (i >= original || !stays (files[i], program))
        {
            unprotect (root + "/" + files[i]);
            SDL_RemovePath ((root + "/" + files[i]).c_str ());
        }
    // The folders are empty now
    for (size_t i = files.size (); i-- > 0; )
        for (size_t slash = files[i].rfind ('/'); slash != std::string::npos; slash = files[i].rfind ('/', slash - 1))
        {
            const std::string part = files[i].substr (0, slash), dir = root + "/" + part;
            std::vector<std::string> names;

            if (samename (part, "base") || samename (part, program) || !SDL_EnumerateDirectory (dir.c_str (), collect, &names) || !names.empty ())
                break;
            SDL_RemovePath (dir.c_str ());
        }
    return 0;
}

// Puts everything back. Saved games of the DOS version that are newer than the ones in the archive stay.
// Returns 0 if it worked, the archive has to stay otherwise.
int Backup_Restore (const char *folder, const char *archive)
{
    std::vector<entry_t> entries;
    std::string data;
    SDL_IOStream *const file = SDL_IOFromFile (archive, "rb");
    bool ok = file && readlist (file, &entries) && check (archive, entries.size ());

    for (size_t i = 0; ok && i < entries.size (); i++)
    {
        const std::string path = std::string (folder) + "/" + entries[i].name;

        if (newer (path) && SDL_GetPathInfo (path.c_str (), NULL))
            continue;
        for (size_t slash = entries[i].name.find ('/'); slash != std::string::npos; slash = entries[i].name.find ('/', slash + 1))
            SDL_CreateDirectory ((std::string (folder) + "/" + entries[i].name.substr (0, slash)).c_str ());
        unprotect (path);
        ok = readentry (file, entries[i], &data) && SDL_SaveFile (path.c_str (), data.data (), data.size ());
    }
    if (file)
        SDL_CloseIO (file);
    return ok ? 0 : 1;
}
