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

enum { STICKS_MODERN, STICKS_SWAPPED, STICKS_CLASSIC };

void Port_ReadSettings (void);
void Port_SelectGame (void);
int Port_ImportSaves (void);
int Port_CheckData (void);
bool KnownDataVersion (const char *name);         // wl_menu.cpp
void Port_SaveSetting (const char *key, int value);

#endif
