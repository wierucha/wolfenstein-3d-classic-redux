// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Steam drop-in additions: settings file and the choice of the game data.

#include "wl_def.h"
#include "port.h"
#include "triad.h"

extern const char *param_game;
extern boolean param_nowait;

int port_scale = 2;
int port_turnspeed = 5;
int port_deadzone = 24;
int port_rumble = 100;
int port_sticks = STICKS_MODERN;
int port_padicons = PADICONS_AUTO;
int port_smooth = 1;
int port_widescreen = 0;
int port_map = 0;
int port_counter = 0;
int port_easypickups = 0;
int port_onesound = 0;
int port_bumpsound = 1;
int port_soundvolume = 100;
int port_musicvolume = 100;

#define SETTINGSFILE "wolf3d.ini"

static const char defaultsettings[] =
    "; Settings for Wolfenstein 3D Classic Redux by wierucha\r\n"
    "\r\n"
    "; 1 = skip the intro screens\r\n"
    "skipintro=0\r\n"
    "\r\n"
    "; 1 = borderless fullscreen, 0 = window (Alt+Enter toggles)\r\n"
    "fullscreen=1\r\n"
    "\r\n"
    "; Detail of the picture, 1 = original, 2 = medium, 4 = high, 6 = maximum\r\n"
    "; Everything from here on can be changed in the menus of the game too\r\n"
    "scale=2\r\n"
    "\r\n"
    "; 1 = fill a wide screen, 0 = original 4:3\r\n"
    "widescreen=0\r\n"
    "\r\n"
    "; 1 = smooth motion on any screen, 0 = original 70 steps per second\r\n"
    "smooth=1\r\n"
    "\r\n"
    "; Controller: right stick speed 1-10, stick dead zone in percent, vibration 0-100\r\n"
    "turnspeed=5\r\n"
    "deadzone=24\r\n"
    "rumble=100\r\n"
    "\r\n"
    "; 0 = move left, turn right, 1 = swapped, 2 = move and turn on the left stick\r\n"
    "sticks=0\r\n"
    "\r\n"
    "; Buttons in the prompts, 0 = the ones of the controller, 1 = Xbox, 2 = PlayStation, 3 = Steam Deck\r\n"
    "buttons=0\r\n"
    "\r\n"
    "; Volume 0-100\r\n"
    "soundvolume=100\r\n"
    "musicvolume=100\r\n"
    "\r\n"
    "; 0 = no sound when walking into a wall\r\n"
    "bumpsound=1\r\n"
    "\r\n"
    "; 1 = only one digitized sound at a time, like in 1992\r\n"
    "onesound=0\r\n"
    "\r\n"
    "; Not in the original, 1 = on: map with Tab or up on the directional pad, counter of kills, secrets and treasure,\r\n"
    "; easier pickups\r\n"
    "map=0\r\n"
    "counter=0\r\n"
    "easypickups=0\r\n";

static int clampint (int value, int low, int high)
{
    return value < low ? low : value > high ? high : value;
}

static void applysetting (const char *key, const char *value)
{
    if (!SDL_strcasecmp(key, "fullscreen"))
        fullscreen = atoi(value) != 0;
    else if (!SDL_strcasecmp(key, "scale"))
        port_scale = clampint(atoi(value), 1, 6);
    else if (!SDL_strcasecmp(key, "skipintro"))
        param_nowait = atoi(value) != 0;
    else if (!SDL_strcasecmp(key, "turnspeed"))
        port_turnspeed = clampint(atoi(value), 1, 10);
    else if (!SDL_strcasecmp(key, "deadzone"))
        port_deadzone = clampint(atoi(value), 5, 80);
    else if (!SDL_strcasecmp(key, "rumble"))
        port_rumble = clampint(atoi(value), 0, 100);
    else if (!SDL_strcasecmp(key, "sticks"))
        port_sticks = clampint(atoi(value), STICKS_MODERN, STICKS_CLASSIC);
    else if (!SDL_strcasecmp(key, "buttons"))
        port_padicons = clampint(atoi(value), PADICONS_AUTO, PADICONS_DECK);
    else if (!SDL_strcasecmp(key, "smooth"))
        port_smooth = atoi(value) != 0;
    else if (!SDL_strcasecmp(key, "widescreen"))
        port_widescreen = atoi(value) != 0;
    else if (!SDL_strcasecmp(key, "map"))
        port_map = atoi(value) != 0;
    else if (!SDL_strcasecmp(key, "counter"))
        port_counter = atoi(value) != 0;
    else if (!SDL_strcasecmp(key, "easypickups"))
        port_easypickups = atoi(value) != 0;
    else if (!SDL_strcasecmp(key, "onesound"))
        port_onesound = atoi(value) != 0;
    else if (!SDL_strcasecmp(key, "bumpsound"))
        port_bumpsound = atoi(value) != 0;
    else if (!SDL_strcasecmp(key, "soundvolume"))
        port_soundvolume = clampint(atoi(value), 0, 100);
    else if (!SDL_strcasecmp(key, "musicvolume"))
        port_musicvolume = clampint(atoi(value), 0, 100);
}

static void settingspath (char *path, size_t size)
{
    const char *const base = SDL_GetBasePath();

    snprintf(path, size, "%s%s", base ? base : "", SETTINGSFILE);
}

// Changes one value in wolf3d.ini, everything else in the file stays as it is.
void Port_SaveSetting (const char *key, int value)
{
    char path[1024], line[256], name[32];
    char text[8192] = "";
    size_t length = 0;
    bool found = false;

    settingspath(path, sizeof(path));

    FILE *file = fopen(path, "rb");
    if (file != NULL)
    {
        while (fgets(line, sizeof(line), file))
        {
            if (line[0] != ';' && sscanf(line, " %31[a-zA-Z]", name) == 1 && !SDL_strcasecmp(name, key))
            {
                if (found)
                    continue;
                snprintf(line, sizeof(line), "%s=%d\r\n", key, value);
                found = true;
            }
            const size_t add = strlen(line);
            if (length + add + 64 > sizeof(text))
            {
                fclose(file);
                return;             // not our file, leave it alone
            }
            memcpy(text + length, line, add + 1);
            length += add;
        }
        fclose(file);
    }
    if (!found)
        length += snprintf(text + length, sizeof(text) - length, "%s%s=%d\r\n",
                           length && text[length - 1] != '\n' ? "\r\n" : "", key, value);

    file = fopen(path, "wb");
    if (file != NULL)
    {
        fwrite(text, 1, length, file);
        fclose(file);
    }
}

// Reads wolf3d.ini next to the executable, it is created with the defaults if it is missing.
// The command line is parsed afterwards and has precedence.
void Port_ReadSettings (void)
{
    char path[1024];

    fullscreen = true;
    settingspath(path, sizeof(path));

    FILE *file = fopen(path, "rb");
    if (file == NULL)
    {
        file = fopen(path, "wb");
        if (file != NULL)
            fputs(defaultsettings, file);

        // Matches the 800 lines of the screen
        if (IN_SteamDeck())
        {
            if (file != NULL)
                fclose(file);
            file = NULL;
            port_scale = 4;
            Port_SaveSetting("scale", port_scale);
        }
    }
    else
    {
        char line[256];

        while (fgets(line, sizeof(line), file))
        {
            char key[32], value[64];

            if (line[0] != ';' && sscanf(line, " %31[a-zA-Z] = %63s", key, value) == 2)
                applysetting(key, value);
        }
    }
    if (file != NULL)
        fclose(file);

    screenWidth = 320 * port_scale;
    screenHeight = 200 * port_scale;
}

// Finds the data of Wolfenstein 3D: all six episodes, the first three or the shareware episode.
// Otherwise Spear of Destiny. Its data in the Steam release of Wolfenstein 3D is left to the release of its own.
const char *Port_FindGame (void)
{
    static const char *const games[] = { "wl6", "wl3", "wl1" };

    BuildDataDirList();

    for (size_t g = 0; g < lengthof(games); g++)
        for (int i = 0; i < numdatadirs; i++)
            if (DataSetComplete(datadirs[i], games[g], games[g]))
            {
                datadir = datadirs[i];
                return games[g];
            }

    if (Mission_Find(0) != NULL)
        return "sod";

    for (int i = 0; i < numdatadirs; i++)
        if (DataSetComplete(datadirs[i], "sdm", "sdm"))
        {
            datadir = datadirs[i];
            return "sdm";
        }
    return NULL;
}

void Port_SelectGame (void)
{
    if (param_game != NULL || param_mission > 0)
        return;

    param_game = Port_FindGame();
    if (param_game == NULL && !Triad_Find())
        Quit("Wolfenstein 3D or Spear of Destiny was not found.\n\nRun the setup again, or put wolf3dport.exe "
             "into the folder of the game,\nwhere files like VSWAP.WL6 or VSWAP.SOD are.");
}

// Used by the installer. Returns 0 if the port can play the game data, 1 = not found, 2 = other version
int Port_CheckData (void)
{
    const char *const game = Port_FindGame();

    return game == NULL ? 1 : KnownDataVersion(game) ? 0 : 2;
}
