// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Smooth motion: draws the moment between two steps of the game. The game itself is not affected.
#ifndef SMOOTH_H
#define SMOOTH_H

extern float smoothangle;       // fraction of a degree to add to the view, only while drawing

void Smooth_Reset (void);
void Smooth_WaitForTic (void);  // draws extra frames until the next step is due
void Smooth_BeginStep (void);   // remembers the state before a step
void Smooth_EndStep (void);
int Smooth_Share (int moved, float *rest);  // the part of a mouse movement that belongs to this step
void Smooth_Refresh (void);     // ThreeDRefresh() for the current moment

#endif
