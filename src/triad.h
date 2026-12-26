// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// "Wolfenstein 3-D Part Two: Rise of the Triad", the prototype of November 1993. It is not a version of
// Wolfenstein 3D like the one of September (rott0993.h) but the first program of the engine that Rise of the
// Triad was finished with, and has files of its own: ROTT.WAD and one map. There are no sounds, weapons,
// items or damage yet. The rules were rebuilt from the behavior of the DOS program.
//
// triad.cpp: files, map, doors, actors, player. triad_draw.cpp: the view and the map. triad_menu.cpp: the rest.
#ifndef TRIAD_H
#define TRIAD_H

#define TRIADMAP    128                 // tiles in both directions
#define TRIADSTEPS  35                  // steps of the game in a second
#define TRIADFOCAL  0x5700              // the eye is so far behind the player

// Values of the tile map, the low bits are the number of the texture or the door
#define TT_DOOR     0x8000
#define TT_MASKED   0x2000              // a wall in the middle of the tile with transparent parts
#define TT_NUMBER   0x0fff

struct triaddoor_t
{
    int texture;
    byte tilex, tiley;
    bool vertical;                      // the way through leads from west to east
    bool split;                         // opens from the middle
    enum { OPEN, CLOSED, OPENING, CLOSING } action;
    int ticcount;
    int position;                       // 0 = closed, 0xffff = open
};

struct triadstatic_t
{
    byte tilex, tiley;
    int lump, firstlump;
    int frames, frame, ticcount, tics;
    bool bonus;                         // not drawn if the player stands on it
};

struct triadactor_t
{
    bool used, active;
    byte kind;
    int state, ticcount;
    unsigned flags;
    int distance;                       // to the center of the tile ahead, negative: waits for a door
    byte dir;                           // 0 = east, 2 = north, 4 = west, 6 = south, 8 = none
    int x, y;
    int oldx, oldy;                     // before the last step
    int tilex, tiley;
    byte area;
    int angle, speed, reaction;
};

extern word triadtiles[TRIADMAP][TRIADMAP];
extern bool triadseen[TRIADMAP][TRIADMAP];      // floor that is in the view
extern bool triadmapped[TRIADMAP][TRIADMAP];    // walls for the map
extern triaddoor_t triaddoors[];
extern int numtriaddoors;
extern triadstatic_t triadstatics[];
extern int numtriadstatics;
extern triadactor_t triadactors[], triadplayer;
extern int numtriadactors;
extern float triadangle, triadoldangle;         // degrees

// triad.cpp
bool Triad_Find (void);
void Triad_Run (void);
int Triad_Lump (const char *name);              // the last one of this name, quits if it is missing
const byte *Triad_Data (int lump, int *size);
byte *Triad_ReadFile (const char *name, int *size);
void Triad_StartLevel (void);
int Triad_ActorLump (const triadactor_t &ob);
bool Triad_ActorRotates (const triadactor_t &ob);

// triad_draw.cpp
extern bool triadplanes;                        // textures on floor and ceiling
extern int triadviewwidth, triadviewheight;     // of 320x200
extern SDL_Color triadpalette[256];
void Triad_InitDraw (void);
void Triad_DrawView (float between);            // 0 = before the last step, 1 = after it
void Triad_ShowMap (void);

// triad_menu.cpp
enum { TRIADMENU_NEWGAME, TRIADMENU_BACK, TRIADMENU_TITLE };
void Triad_Title (void);
int Triad_Menu (bool ingame);
void Triad_WaitRelease (void);
void Triad_Quit (void);

#endif
