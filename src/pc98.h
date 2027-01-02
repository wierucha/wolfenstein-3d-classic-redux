// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// The Japanese version for the PC-98 by Imagineer and Infinity.
#ifndef PC98_H
#define PC98_H

#define PC98 (gamelayout->pc98)

// Full screens and parts of them in 98GRAPH.WL6
enum
{
    JP_HELP = 3, JP_HELPPAGES = 10, JP_SEEAGAIN = 52, JP_LEVELEND = 51, JP_YOUWIN = 53, JP_ENDINGS = 54,
    JP_TITLE = 110, JP_CREDITS = 119
};

void Pc98_Setup (void);
void Pc98_DrawPicture (int number, int left, int top);

// The texts of the original pictures are used like letters: LABELMARK and the number of the label.
#define LABELMARK 1

const char *Pc98_Translate (const char *english);
int Pc98_LabelWidth (byte label);
bool Pc98_LabelPixel (byte label, int x, int y);        // y is the row in a line of 13

struct thinglyph_t;
fontstruct *MakeFont (const thinglyph_t *glyphs, int height, int lower = 0);

extern fontstruct *pc98fonts[3];        // in the place of the original ones, NULL = the original

#endif
