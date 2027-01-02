// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Button prompts for Xbox and PlayStation pads and the Steam Deck, drawn as pixel art that fits the original graphics.
#ifndef PADGLYPH_H
#define PADGLYPH_H

// Glyphs are printed like characters. 0xe0 to 0xef are the 16 pad buttons in the order of
// buttonjoy[], both fonts of the games leave these codes empty.
#define GLYPH_FIRST 0xe0
#define GLYPH_DPAD  0xf0
#define GLYPH_LAST  0xf0

#define PAD_A "\xe0"
#define PAD_B "\xe1"
#define PAD_DPAD "\xf0"

#define IsPadGlyph(ch) ((byte)(ch) >= GLYPH_FIRST && (byte)(ch) <= GLYPH_LAST)

int PadGlyphSize (bool big);                            // height, 9 or 11
int PadGlyphWidth (byte ch, bool big);
bool PadGlyphPixel (byte ch, bool big, int x, int y, SDL_Color *color);
int PadGlyphIndex (const SDL_Color &color);             // nearest color of the game palette

// 5x5, for the bottom line of the menus
#define PADMINI_SIZE 5
bool PadMiniPixel (byte ch, int x, int y, SDL_Color *color);

void PadGlyphDraw (byte ch, bool big, int x, int y);    // in 320x200 coordinates
const char *PadAnswers (bool pad);
void PadPrompt (const char *in, char *out, size_t size, bool pad); // replaces the keys Y and N of a question

#endif
