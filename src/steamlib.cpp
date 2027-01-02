// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Only for the installer on the Steam Deck: puts games into the Steam library and takes them out again. Steam has to be
// closed. The list of these games is shortcuts.vdf, the versions of Proton are in config.vdf. A file that cannot be read
// completely is left alone, and everything that is not ours stays byte for byte.

#include <string.h>
#include <string>
#include <vector>
#include "wl_def.h"
#include "port.h"

typedef unsigned char byte_t;

static bool load (const std::string &path, std::string *out)
{
    size_t size = 0;
    void *const data = SDL_LoadFile (path.c_str (), &size);

    if (!data)
        return false;
    out->assign ((const char *) data, size);
    SDL_free (data);
    return true;
}

// The old file stays next to the new one
static bool save (const std::string &path, const std::string &data)
{
    const std::string temp = path + ".new";
    std::string old;

    if (load (path, &old) && !SDL_SaveFile ((path + ".classic-redux.bak").c_str (), old.data (), old.size ()))
        return false;
    if (!SDL_SaveFile (temp.c_str (), data.data (), data.size ()) || !SDL_RenamePath (temp.c_str (), path.c_str ()))
    {
        SDL_RemovePath (temp.c_str ());
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// shortcuts.vdf: every value has a byte for its type, a name that ends with 0, and the data

struct shortcut_t
{
    std::string body;           // everything behind the number
    std::string exe;
    Uint32 appid;
};

static bool readstring (const std::string &data, size_t *pos, std::string *out)
{
    const size_t end = data.find ('\0', *pos);

    if (end == std::string::npos)
        return false;
    *out = data.substr (*pos, end - *pos);
    *pos = end + 1;
    return true;
}

// Goes behind the end of a list
static bool readmap (const std::string &data, size_t *pos, shortcut_t *game, int depth)
{
    while (*pos < data.size () && depth < 16)
    {
        const byte_t type = (byte_t) data[(*pos)++];
        std::string name, value;
        size_t bytes = 0;

        if (type == 8)
            return true;
        if (!readstring (data, pos, &name))
            return false;
        if (type == 0)
        {
            if (!readmap (data, pos, NULL, depth + 1))
                return false;
        }
        else if (type == 1)
        {
            if (!readstring (data, pos, &value))
                return false;
            if (game && !SDL_strcasecmp (name.c_str (), "exe"))
                game->exe = value;
        }
        else if (type == 2 || type == 3 || type == 4 || type == 6)
            bytes = 4;
        else if (type == 7 || type == 10)
            bytes = 8;
        else
            return false;
        if (data.size () - *pos < bytes)
            return false;
        if (type == 2 && game && !SDL_strcasecmp (name.c_str (), "appid"))
            for (int i = 0; i < 4; i++)
                game->appid |= (Uint32) (byte_t) data[*pos + i] << 8 * i;
        *pos += bytes;
    }
    return false;
}

static bool readshortcuts (const std::string &path, std::vector<shortcut_t> *games)
{
    std::string data, name;
    size_t pos = 1;

    games->clear ();
    if (!SDL_GetPathInfo (path.c_str (), NULL))
        return true;                                    // Steam makes it with the first game
    if (!load (path, &data))
        return false;
    if (data.empty ())
        return true;
    if (data[0] != 0 || !readstring (data, &pos, &name) || SDL_strcasecmp (name.c_str (), "shortcuts"))
        return false;
    while (pos < data.size ())
    {
        const byte_t type = (byte_t) data[pos++];
        shortcut_t game;

        if (type == 8)
            return data.size () - pos <= 1;             // only the end of the file is left
        if (type != 0 || !readstring (data, &pos, &name))
            return false;
        const size_t start = pos;
        game.appid = 0;
        if (!readmap (data, &pos, &game, 0))
            return false;
        game.body = data.substr (start, pos - start);
        games->push_back (game);
    }
    return false;
}

static bool writeshortcuts (const std::string &path, const std::vector<shortcut_t> &games)
{
    std::string data ("\0shortcuts\0", 11);

    for (size_t i = 0; i < games.size (); i++)
        data += '\0' + std::to_string (i) + '\0' + games[i].body;
    data += "\x08\x08";
    return save (path, data);
}

static std::string text (const char *name, const std::string &value)
{
    return '\1' + std::string (name) + '\0' + value + '\0';
}

static std::string number (const char *name, Uint32 value)
{
    std::string out = '\2' + std::string (name) + '\0';

    for (int i = 0; i < 4; i++)
        out += (char) (value >> 8 * i);
    return out;
}

// ---------------------------------------------------------------------------
// The other files of Steam are text: "name" "value" or "name" { ... }

struct token_t
{
    char type;                  // " { } or 0 at the end, ! = broken file
    std::string value;
    size_t start, end;
};

static token_t nexttoken (const std::string &data, size_t pos)
{
    token_t token = { 0, "", 0, 0 };

    for (;; pos++)
    {
        if (pos + 1 < data.size () && data[pos] == '/' && data[pos + 1] == '/')
            while (pos < data.size () && data[pos] != '\n')
                pos++;
        if (pos >= data.size ())
        {
            token.start = token.end = data.size ();
            return token;
        }
        if (!strchr (" \t\r\n", data[pos]))
            break;
    }
    token.start = pos;
    token.type = data[pos++];
    if (token.type == '"')
    {
        while (pos < data.size () && data[pos] != '"')
        {
            if (data[pos] == '\\' && pos + 1 < data.size ())
                pos++;
            token.value += data[pos++];
        }
        if (pos++ >= data.size ())
            token.type = '!';
    }
    else if (token.type != '{' && token.type != '}')
        token.type = '!';
    token.end = pos;
    return token;
}

struct block_t
{
    std::string path;           // of all names, in lowercase, each one with a / in front
    std::string value;          // if it is not a list
    size_t start;               // of the name
    size_t inside;              // behind the {
    size_t end;                 // behind the }
};

static bool readtext (const std::string &data, std::vector<block_t> *blocks)
{
    std::vector<size_t> open;
    std::string path;
    size_t pos = 0;

    blocks->clear ();
    for (;;)
    {
        const token_t name = nexttoken (data, pos);

        if (name.type == 0)
            return open.empty ();
        if (name.type == '}')
        {
            if (open.empty ())
                return false;
            (*blocks)[open.back ()].end = name.end;
            path.erase (path.rfind ('/'));
            open.pop_back ();
            pos = name.end;
            continue;
        }
        const token_t value = nexttoken (data, name.end);
        if (name.type != '"' || (value.type != '"' && value.type != '{'))
            return false;

        std::string key = name.value;
        for (size_t i = 0; i < key.size (); i++)
            key[i] = key[i] == '/' ? '|' : (char) SDL_tolower ((byte_t) key[i]);
        const block_t block = { path + "/" + key, value.type == '"' ? value.value : "", name.start, value.end, value.end };
        blocks->push_back (block);
        if (value.type == '{')
        {
            path = block.path;
            open.push_back (blocks->size () - 1);
        }
        pos = value.end;
    }
}

static const char steampath[] = "/installconfigstore/software/valve/steam";

// The version of Proton for a game. An empty name removes it.
static bool setproton (const std::string &path, Uint32 appid, const std::string &tool)
{
    std::vector<block_t> blocks;
    std::string data;
    const std::string mapping = std::string (steampath) + "/compattoolmapping", id = std::to_string (appid), entry = mapping + "/" + id;
    const block_t *steam = NULL, *list = NULL, *game = NULL;

    if (!load (path, &data) || !readtext (data, &blocks))
        return false;
    for (size_t i = 0; i < blocks.size (); i++)
    {
        if (blocks[i].path == steampath)
            steam = &blocks[i];
        if (blocks[i].path == mapping)
            list = &blocks[i];
        if (blocks[i].path == entry)
            game = &blocks[i];
    }
    if (tool.empty ())
    {
        if (!game)
            return true;
        size_t start = game->start;
        while (start > 0 && strchr (" \t", data[start - 1]))
            start--;
        const size_t end = data.find ('\n', game->end);
        data.erase (start, (end == std::string::npos ? game->end : end + 1) - start);
        return save (path, data);
    }
    if (game)
        return true;                                    // the player can have changed it
    if (!steam)
        return false;

    const std::string tabs = "\n\t\t\t\t";
    std::string out = tabs + "\t\"" + id + "\"" + tabs + "\t{" + tabs + "\t\t\"name\"\t\t\"" + tool + "\"" + tabs + "\t\t\"config\"\t\t\"\"" + tabs
                      + "\t\t\"priority\"\t\t\"250\"" + tabs + "\t}";
    if (!list)
        out = tabs + "\"CompatToolMapping\"" + tabs + "{" + out + tabs + "}";
    data.insert (list ? list->inside : steam->inside, out);
    return save (path, data);
}

static SDL_EnumerationResult SDLCALL collect (void *userdata, const char *, const char *name)
{
    static_cast<std::vector<std::string> *> (userdata)->push_back (name);
    return SDL_ENUM_CONTINUE;
}

// The folders of all accounts on this device, the one that was used last comes first
static std::vector<std::string> accounts (const std::string &root)
{
    std::vector<std::string> names, out;
    std::vector<block_t> blocks;
    std::string data, recent;
    Sint64 newest = -1;

    SDL_EnumerateDirectory ((root + "/userdata").c_str (), collect, &names);
    for (size_t i = 0; i < names.size (); i++)
    {
        const std::string dir = root + "/userdata/" + names[i] + "/config";
        SDL_PathInfo info;

        if (names[i] == "0" || names[i].find_first_not_of ("0123456789") != std::string::npos || !SDL_GetPathInfo (dir.c_str (), &info))
            continue;
        const bool settings = SDL_GetPathInfo ((dir + "/localconfig.vdf").c_str (), &info);
        if (settings && info.modify_time > newest)
        {
            newest = info.modify_time;
            out.insert (out.begin (), dir);
        }
        else
            out.push_back (dir);
    }
    if (load (root + "/config/loginusers.vdf", &data) && readtext (data, &blocks))
        for (size_t i = 0; i < blocks.size (); i++)
            if (blocks[i].value == "1" && blocks[i].path.size () > 18 && !strcmp (strrchr (blocks[i].path.c_str (), '/'), "/mostrecent"))
                recent = std::to_string ((Uint32) SDL_strtoull (blocks[i].path.c_str () + strlen ("/users/"), NULL, 10));
    for (size_t i = 1; i < out.size (); i++)
        if (out[i] == root + "/userdata/" + recent + "/config")
        {
            const std::string dir = out[i];
            out.erase (out.begin () + i);
            out.insert (out.begin (), dir);
        }
    return out;
}

// Prints the number of the game. Returns 0 if it worked, 2 if only the version of Proton could not be set.
int Steam_Add (const char *root, const char *name, const char *folder, const char *program, const char *icon, const char *tool)
{
    const std::vector<std::string> dirs = accounts (root);
    const std::string exe = "\"" + std::string (folder) + "/" + program + "\"", key = exe + name;
    std::vector<shortcut_t> games;
    Uint32 appid = SDL_crc32 (0, key.data (), key.size ()) | 0x80000000;
    bool known = false;

    if (dirs.empty () || !readshortcuts (dirs[0] + "/shortcuts.vdf", &games))
        return 1;
    for (size_t i = 0; i < games.size () && !known; i++)
        if (games[i].exe == exe || "\"" + games[i].exe + "\"" == exe)
        {
            known = true;
            appid = games[i].appid;
        }
    if (!known)
    {
        for (size_t i = 0; i < games.size (); i++)
            if (games[i].appid == appid)
            {
                appid = (appid + 1) | 0x80000000;
                i = (size_t) -1;
            }
        shortcut_t game;
        game.exe = exe;
        game.appid = appid;
        game.body = number ("appid", appid) + text ("AppName", name) + text ("Exe", exe) + text ("StartDir", "\"" + std::string (folder) + "/\"")
                    + text ("icon", icon) + text ("ShortcutPath", "") + text ("LaunchOptions", "") + number ("IsHidden", 0) + number ("AllowDesktopConfig", 1)
                    + number ("AllowOverlay", 1) + number ("OpenVR", 0) + number ("Devkit", 0) + text ("DevkitGameID", "") + number ("DevkitOverrideAppID", 0)
                    + number ("LastPlayTime", 0) + text ("FlatpakAppID", "") + '\0' + "tags" + '\0' + '\x08' + '\x08';
        games.push_back (game);
        if (!writeshortcuts (dirs[0] + "/shortcuts.vdf", games))
            return 1;
    }
    printf ("%u\n", (unsigned) appid);
    return setproton (std::string (root) + "/config/config.vdf", appid, tool) ? 0 : 2;
}

// Removes the game from all accounts
int Steam_Remove (const char *root, const char *folder, const char *program)
{
    const std::vector<std::string> dirs = accounts (root);
    const std::string exe = "\"" + std::string (folder) + "/" + program + "\"";
    bool ok = true;

    for (size_t i = 0; i < dirs.size (); i++)
    {
        std::vector<shortcut_t> games;
        std::vector<Uint32> gone;

        if (!readshortcuts (dirs[i] + "/shortcuts.vdf", &games))
        {
            ok = false;
            continue;
        }
        for (size_t j = games.size (); j-- > 0; )
            if (games[j].exe == exe || "\"" + games[j].exe + "\"" == exe)
            {
                gone.push_back (games[j].appid);
                games.erase (games.begin () + j);
            }
        if (gone.empty ())
            continue;
        ok = writeshortcuts (dirs[i] + "/shortcuts.vdf", games) && ok;
        for (size_t j = 0; j < gone.size (); j++)
            ok = setproton (std::string (root) + "/config/config.vdf", gone[j], "") && ok;
    }
    return ok ? 0 : 1;
}

// Steam wants a picture, the largest one in our icon files is a PNG file
int Steam_Icon (const char *iconfile, const char *picture)
{
    std::string data;

    if (!load (iconfile, &data) || data.size () < 6)
        return 1;
    for (size_t i = 0; i < (byte_t) data[4] && 22 + 16 * i <= data.size (); i++)
    {
        const size_t at = 6 + 16 * i;
        size_t size = 0, start = 0;

        for (int j = 0; j < 4; j++)
        {
            size |= (size_t) (byte_t) data[at + 8 + j] << 8 * j;
            start |= (size_t) (byte_t) data[at + 12 + j] << 8 * j;
        }
        if (data[at] == 0 && start + size <= data.size () && !data.compare (start, 4, "\x89PNG"))
            return SDL_SaveFile (picture, data.data () + start, size) ? 0 : 1;
    }
    return 1;
}
