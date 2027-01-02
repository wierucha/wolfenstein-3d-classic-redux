// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// The builds of March and April 1992. Their rules were taken from the reconstructed sources of
// gamesrc-ver-recreation and compared with the programs themselves.

#ifndef PROTO92_H
#define PROTO92_H

enum { PROTO_NONE = 0, PROTO_MAR12 = 312, PROTO_MAR14 = 314, PROTO_APR13 = 413, PROTO_APR16 = 416 };

#define PROTO       (gamelayout->proto)
#define PROTOMARCH  (PROTO && PROTO < 400)

// Their demos need the mistakes of the time as well
#define EARLYDEMO   (PROTO && DEMOCOND_ORIG)

#define FIRESND     SCHABBSTHROWSND     // the only shot of the enemies, it has the place of the later sound

// Fills in the layout if the file sizes are the ones of an early build
bool Proto_FindLayout (long numoffsets, int numwalls, int numsprites, long numaudio, gamelayout_t *layout);
void Proto_Setup (void);                // changes the actors and items, once at the start

const int *Proto_DigiMap (void);
int  Proto_Song (void);                 // the music of the current level
void Proto_Colors (byte *ceiling, byte *floor);
int  Proto_BossHitPoints (void);
bool Proto_HasDemo (void);
int  Proto_Random (int limit);           // the other random numbers, only for the demos before 1.4
void Proto_DemoSeed (int demonumber, bool loaded);

bool Proto_LevelCompleted (void);       // false: the build has the usual screen
void Proto_Victory (void);
void Proto_Attention (void);
void Proto_Preload (void);              // the window of March 12
void Proto_TitleLoop (void);

#endif
