// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// The prototype of September 1993, in which Wolfenstein begins to turn into Rise of the Triad

#ifndef ROTT0993_H
#define ROTT0993_H

#define ROTT        (gamelayout->rott)
#define ROTTLEVELS  6                   // the last maps, 61 to 66, they are not part of an episode

// Fills in the layout if there are 147 graphics, only this prototype and the source license sets have so many
bool Rott_FindLayout (gamelayout_t *layout, long numoffsets, bool newmaps);
void Rott_CheckKeys (void);
void Rott_NextPlaneMode (void);         // for the controller
void Rott_DrawPlanes (byte *vbuf, unsigned vbufPitch);

#endif
