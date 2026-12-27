// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Steam drop-in additions: settings file and shared pad settings.
#ifndef PORT_H
#define PORT_H

extern int port_scale;          // render scale, 1 = 320x200
extern int port_turnspeed;      // 1 to 10
extern int port_deadzone;       // percent
extern int port_rumble;         // percent, 0 = off
extern int port_sticks;
extern int port_padicons;       // which buttons are shown
extern int port_smooth;         // draw frames between the steps of the game
extern int port_widescreen;

// Not in the original, everything is off at first
extern int port_map;            // Tab or the right stick shows the rooms that were seen
extern int port_counter;        // kills, secrets and treasure on the screen
extern int port_easypickups;    // take items that are not in front of the player
extern int port_onesound;       // a single digitized sound at a time like a Sound Blaster

extern int port_bumpsound;      // the sound of walking into a wall
extern int port_soundvolume;    // percent
extern int port_musicvolume;

enum { PADICONS_AUTO, PADICONS_XBOX, PADICONS_PS, PADICONS_DECK };
enum { STICKS_MODERN, STICKS_SWAPPED, STICKS_CLASSIC };

void Port_ReadSettings (void);
void Port_SelectGame (void);
int Port_ImportSaves (void);
void Port_ImportRequested (void);
int Port_CheckData (void);
const char *Port_FindGame (void);
bool KnownDataVersion (const char *name);         // wl_menu.cpp
void Port_SaveSetting (const char *key, int value);

void LoadSignon (byte *picture);                  // exesignon.cpp

// automap.cpp
void Map_Forget (void);
void Map_Look (void);
void Map_Show (void);
boolean Map_KeyPressed (void);
void Map_Save (FILE *file);
void Map_Load (FILE *file);
void DrawCounter (void);
void Notice (const char *text);

// padkeys.cpp
boolean Pad_CheckKeys (void);
void Pad_Release (void);
extern boolean counterhidden;
bool CA_LevelExists (int level);                  // id_ca.cpp

// mission.cpp
#define MISSIONPICW 64
#define MISSIONPICH 40
extern int mission;             // 1 to 3 while Spear of Destiny runs, otherwise 0
extern char saveextension[5];   // of saved games and scores, wl_menu.cpp
const char *Mission_Find (int wanted);
const char *Mission_Extension (void);
const char *Mission_Graphics (void);
bool Mission_Available (int number);
int Mission_Count (void);
const char *Mission_Name (int number);
void Mission_Switch (int number);
void Mission_Save (FILE *file);
bool Mission_Load (FILE *file);
int Mission_FromWalls (int level, const byte *tiles);
void Mission_DrawPicture (int number, int left, int top);

void InitDigiMap (void);                          // wl_main.cpp
void SD_UnloadDigi (void);                        // id_sd.cpp
void SD_ReloadDigi (void);
void CA_ReloadMaps (void);                        // id_ca.cpp
bool CA_ReadWalls (const char *ext, int level, word *walls);

#endif
