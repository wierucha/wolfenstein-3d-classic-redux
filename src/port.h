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

enum { STICKS_MODERN, STICKS_SWAPPED, STICKS_CLASSIC };

void Port_ReadSettings (void);
void Port_SelectGame (void);
int Port_ImportSaves (void);
int Port_CheckData (void);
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

#endif
