// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// The versions for the Macintosh and the Super Nintendo. Both are the same game with other levels, weapons
// and enemies than on the PC. The levels are turned into the maps of the PC, the rules are in burger.cpp,
// and macfile.cpp and snesfile.cpp read the files.
#ifndef BURGER_H
#define BURGER_H

#include <algorithm>
#include <string>
#include <vector>

#define MACGAME  (gamelayout && gamelayout->burger == 1)
#define MACFULL  (MACGAME && !bdata.firstencounter)     // the game with 90 levels has some rules of its own
#define SNESGAME (gamelayout && gamelayout->burger == 2)
#define BURGER   (gamelayout && gamelayout->burger)

// Sprites in the order of the Macintosh version, the states use these numbers as their shapes
enum
{
    B_NONE, B_MISSILE, B_MISSBOOM, B_GAMEOVER, B_ENMISSILE, B_FIREBALL, B_FIREBOOM, B_NEEDLE, B_VICTORY,
    B_DKNIGHT, B_DOG = B_DKNIGHT + 11, B_GUARD = B_DOG + 10, B_HANS = B_GUARD + 11, B_HITLER = B_HANS + 10,
    B_UBER = B_HITLER + 10, B_MHITLER = B_UBER + 11, B_MUTANT = B_MHITLER + 11, B_OFFICER = B_MUTANT + 11,
    B_SCHABBS = B_OFFICER + 11, B_SS = B_SCHABBS + 9, B_TRANS = B_SS + 11,
    B_PUDDLE = B_TRANS + 10, B_BARREL, B_TABLE, B_LAMP, B_CHANDELIER, B_DOGFOOD, B_COLUMN, B_TREE, B_FLAG, B_PLANT,
    B_POT, B_DEBRIS, B_LIGHT, B_BUCKET, B_ARMOR, B_CAGE, B_GOLDKEY, B_SILVERKEY, B_BACKPACK, B_AMMOCASE, B_FOOD,
    B_HEALTH, B_AMMO, B_MACHINEGUN, B_CHAINGUN, B_CROSS, B_CHALICE, B_CHEST, B_CROWN, B_ONEUP, B_WOODBARREL,
    B_WELL, B_FLAMETHROWER, B_GASCAN, B_LAUNCHER, B_MISSILES, B_GHOST, NUMBSPRITES = B_GHOST + 4
};

// Sounds in the order of the Macintosh version
enum
{
    BS_SWITCH, BS_GETKEY, BS_BONUS, BS_DOOR, BS_DOGBARK, BS_DOGDIE, BS_SIGHT, BS_SIGHT2, BS_DIE, BS_DIE2,
    BS_BODYFALL, BS_PAIN, BS_GETAMMO, BS_KNIFE, BS_PISTOL, BS_MACHINEGUN, BS_CHAINGUN, BS_FLAME, BS_ROCKET,
    BS_PUSHWALL, BS_PUSHWALLEND, BS_GUTEN, BS_SHIT, BS_HEAL, BS_THUMBSUP, BS_EXTRA, BS_OUCH, BS_OUCH2,
    BS_PLAYERDIE, BS_HITWALL, BS_KNIFEMISS, BS_BIGGUN, BS_COMEHERE, BS_SIGHT3, BS_SIGHT4, BS_OK, BS_MENU,
    BS_HITLERSEE, BS_SHITHEAD, BS_BOOM, BS_LOCKED, BS_MECHSTEP,
    BS_DIEBOSS, BS_DIEMUTANT, BS_SEEGUARD, BS_SEEOFFICER, BS_SEESS, BS_SEEUBER,      // only the Super Nintendo has these
    BS_TEST, NUMBSOUNDS                 // the sample that its sound test plays
};

typedef struct
{
    int width, height;
    std::vector<byte> pixels, mask;     // mask 0 = nothing is there; empty = all of it is
} bpicture_t;

typedef struct
{
    int rate;
    std::vector<byte> samples;          // unsigned
    std::vector<Sint16> fine;           // or with 16 bits
} bsound_t;

typedef struct
{
    int next, secret, par, scenario, floor;     // next and secret -1 = the game is won
} bmapinfo_t;

typedef struct
{
    std::string name;
    std::vector<bmapinfo_t> maps;
    std::vector<int> songs;             // title, intermission, then one for each map
} bepisode_t;

// The map as the cartridge and the Macintosh have it
typedef struct
{
    byte tiles[64][64];                 // 128 = solid, otherwise the number of the room
    byte soundareas[64];
    std::vector<byte> spawns;           // x, y, type, and for the type 98 the wall
    int numspawns;
} bmap_t;

typedef struct
{
    int texturesize, spritesize;
    std::vector<bepisode_t> episodes;
    std::vector<byte> walls[64];        // columns, two for each number: light and dark; from 59 on the doors
    bpicture_t sprites[NUMBSPRITES];
    bsound_t sounds[NUMBSOUNDS];
    int ceiling, floor;                 // colors
    bool firstencounter;                // the small Macintosh game with three levels
} bdata_t;
extern bdata_t bdata;

#define BEATENUP (MACFULL ? 50 : 25)    // health for the faces with blood

// macfile.cpp, snesfile.cpp
bool Mac_Find (const char *dir);        // true if there is a game in this folder
std::vector<std::string> Mac_Files (void);      // that it needs, the program is the first one
void Mac_Load (void);
bool Mac_LoadMap (int episode, int map, bmap_t *out);
bool Snes_Find (const char *dir);
int Snes_Release (const char *path);     // 0 = no such game, 1 = beta, 2 = USA and Europe, 3 = Japan
void Snes_Load (void);
bool Snes_IsBeta (void);
bool Snes_LoadMap (int episode, int map, bmap_t *out);
bpicture_t Snes_Picture (int number);
bpicture_t Snes_HudShape (int number, int *left, int *top);
void Snes_Palette (int number, SDL_Color *palette);
bpicture_t Mac_Picture (int number);    // with its own palette, see Mac_Palette
bpicture_t Mac_Player (int number);
bpicture_t Mac_HudShape (int set, int number, int *left, int *top);
bool Mac_Portrait (int number, bpicture_t *out, SDL_Color *palette);
bool Burger_DrawPortrait (int number, int x, int y);
void Mac_Palette (int number, SDL_Color *palette);

int NearestColor (const SDL_Color *palette, int count, int r, int g, int b);

// macmusic.cpp
void MacMusic_Play (int song, int position);
int MacMusic_Stop (void);               // returns the position
void MacMusic_NoFade (void);
int MacMusic_Position (void);
void MacMusic_Mix (Sint16 *out, int frames, int gain);
bool MacMusic_HaveCD (void);
bool MacMusic_IsDisc (const char *path);
bool MacMusic_CopySongs (const char *image, const char *folder);

// burger.cpp
const char *Burger_Find (const char *wanted);   // "mac", "snes" or NULL
void Burger_FindLayout (gamelayout_t *layout, const char *name);
void Burger_Setup (void);
void Burger_CacheMap (int level);
bool Burger_LevelExists (int level);
void Burger_SpawnThings (void);
void Burger_PlayerThink (objtype *ob);
void Burger_TakeDamage (int points, objtype *attacker);
void Burger_GetBonus (statobj_t *check);
void Burger_TouchTile (int x, int y);
int Burger_InDoor (int x, int y);
void Burger_NewGame (void);
void Burger_Died (void);
bool Burger_LastLevel (void);           // true = there is no other level behind this exit
void Burger_NextLevel (void);
void Burger_Save (FILE *file);
void Burger_Load (FILE *file);
void Burger_DamageActor (objtype *ob, int damage);
void Burger_GivePoints (int points);
bool Mac_CheckCheats (void);            // typed words
extern bool macshowpush;                // one of them shows the walls that can be pushed on the map
bool Snes_BetaMapCode (int code);
bool Snes_MapCode (int code);
void Map_ShowAll (void);                // automap.cpp
int Burger_MenuSong (bool intermission);
void Burger_DrawSprite (byte *vbuf, unsigned pitch, int center, int shape, unsigned height, bool front, int from = 0, int to = 64);
bool Burger_FloorLight (int shape);
int Burger_Exit (int x, int y);
bool Burger_InThisTile (int x, int y);
int Burger_Song (void);

// Pictures of the size of the screen, with the numbers of the Macintosh version
enum { P_BRIEFING = 100, P_MACPLAY = 129, P_TITLE = 133, P_INTERMISSION = 139, P_PSYCHED = 148, P_BURGER, P_PAUSED = 199 };
bpicture_t Burger_Picture (int number);
bpicture_t Burger_HudShape (int set, int number, int *left, int *top);
void Burger_Palette (int number, SDL_Color *palette);
void Snes_LevelCompleted (const int *ratios, int time, int par, int next);
void Snes_MakePassword (int map);
const char *Snes_Password (void);
void Snes_Intro (void);
bool Snes_EnterPassword (void);
const char *Snes_EnteredPassword (void);
void Snes_UsePassword (void);
void Snes_ForgetPassword (void);
void Snes_SavePassword (FILE *file);
void Snes_LoadPassword (FILE *file);
extern int snestotaltime;
void Burger_BlockSight (int x, int y);
int Burger_LevelAfter (void);           // the next one, or -1
void Snes_Briefing (int mission);
void Snes_Credits (void);
bool Snes_CreditsPage (void);
#define SNESDEMOTICS 5                  // time for a step of a demo in 1/60 of a second
const byte *Snes_DemoData (int number);
void Snes_PlayDemo (int number);        // number 0 and 1
void Snes_FindTargets (void);
bool Snes_ReadDemo (void);
bool Snes_Title (void);                 // title picture and its hidden screens
void Snes_PlayMusic (int song, int position);
int Snes_StopMusic (void);
int Snes_MusicPosition (void);
void Snes_MixMusic (Sint16 *out, int frames, int gain);

// burgerhud.cpp
void Burger_SetupHud (void);
bool Burger_HasChunk (int chunk);
void Burger_MakeChunk (int chunk);
void Burger_DrawPaused (void);
void Burger_DrawStatus (void);
void Burger_DrawWeapon (void);
void Burger_UpdateFace (void);
bool Burger_Title (void);
void Burger_LevelCompleted (void);
void Burger_Farewell (void);
void Burger_GetPsyched (void);
void Burger_DeathScene (void);
void Burger_Ending (bool won);
int Snes_Red (void);
void Snes_Tint (double gold, double red);
void Burger_Present (const bpicture_t &picture);
void Burger_Cast (const std::vector<std::string> &names, const char *title, bool beta);
int Burger_WalkShape (int foe, int frame, int *tics);
void Burger_DrawCastText (void);
void Burger_DrawMessage (const char *text);
bpicture_t Snes_MessageText (const char *text);
bpicture_t Snes_CastText (const char *title, const char *name);
int Snes_CastButton (void);
struct mactext_t { int x, y; bool bold; std::string text; };
bool Mac_Farewell (std::vector<mactext_t> *lines, bpicture_t *icon, SDL_Color *palette);

typedef struct
{
    int gas, missiles, maxammo, treasure, nextweapon;
    int machinegun, chaingun, flamethrower, launcher;
    int faceframe, facecount, attackheld, over, oversize;
    int hiddenwall, wallbehind;         // walls that a push wall is just going through
} bstate_t;
extern bstate_t bstate;

#define BURGERSOUND 1000                 // added to the numbers of the sounds above
#define BURGERSONG  1000                 // and to the numbers of the songs
#define BLEVELS 40                      // numbers of the levels of an episode in the maps of the port
#define EPISODELEVELS (BURGER ? BLEVELS : 10)

extern int burgersource;
void SD_PlayBurgerSound (int which, int left, int right, double pitch);
void SD_StopBurgerSound (int which);
int Burger_SoundSource (int number);
void Burger_SoundAt (int number, int32_t x, int32_t y, int source);
const byte *Snes_StereoTable (void);    // volume of the right ear, 15 rows of 15 tiles
int Burger_PcSound (int sound);         // number of the sound in this game, -1 = none

#endif
