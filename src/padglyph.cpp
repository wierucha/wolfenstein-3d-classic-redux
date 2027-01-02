// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Button prompts for Xbox and PlayStation pads and the Steam Deck, drawn as pixel art that fits the original graphics.

#include "wl_def.h"
#include "burger.h"
#include "padglyph.h"

static const SDL_Color white = { 255, 255, 255, 255 }, black = { 0, 0, 0, 255 };
static const SDL_Color green = { 40, 150, 30, 255 }, red = { 200, 20, 20, 255 };
static const SDL_Color blue = { 30, 80, 220, 255 }, yellow = { 240, 180, 0, 255 };
static const SDL_Color light = { 210, 210, 210, 255 }, dark = { 70, 70, 70, 255 };
static const SDL_Color psblue = { 110, 160, 255, 255 }, psred = { 255, 90, 90, 255 };
static const SDL_Color pspink = { 240, 140, 220, 255 }, psgreen = { 70, 220, 150, 255 };

// 3x5 and 5x7 letters, one row per string character group.
struct letter { char ch; const char *small; const char *big; };
static const letter letters[] =
{
    { 'A', ".#.#.#####.##.#", ".###.#...##...#######...##...##...#" },
    { 'B', "##.#.###.#.###.", "####.#...##...#####.#...##...#####." },
    { 'X', "#.##.#.#.#.##.#", "#...##...#.#.#...#...#.#.#...##...#" },
    { 'Y', "#.##.#.#..#..#.", "#...##...#.#.#...#....#....#....#.." },
    { 'L', "#..#..#..#..###", "#....#....#....#....#....#....#####" },
    { 'R', "##.#.###.#.##.#", "####.#...##...#####.#.#..#..#.#...#" },
    { 'T', "###.#..#..#..#.", "#####..#....#....#....#....#....#.." },
    { 'S', ".###...#...###.", ".#####....#.....###.....#....#####." },
    { 'C', ".###..#..#...##", ".#####....#....#....#....#.....####" },
    { 'E', "####..##.#..###", "######....#....####.#....#....#####" },
    { 'H', "#.##.#####.##.#", "#...##...##...#######...##...##...#" },
    { '1', ".#.##..#..#.###", "..#...##....#....#....#....#...###." },
    { '2', "##...#.#.#..###", ".###.#...#....#..##..#...#....#####" },
    { '3', "##...#.#...###.", "####.....#....#.###.....#....#####." }
};

static const char *const names[16] =
{
    "A", "B", "X", "Y", "LB", "RB", "LT", "RT", "<", ">", "LS", "RS", "^", "}", "v", "{"
};

// PlayStation and Steam Deck
static const char *const psnames[16] =
{
    "", "", "", "", "L1", "R1", "L2", "R2", "", "", "L3", "R3", "^", "}", "v", "{"
};

// Cross, circle, square and triangle; 5x5 and 7x7
static const char *const shapes[4][2] =
{
    { "#...#.#.#...#...#.#.#...#", "#.....#.#...#...#.#.....#.....#.#...#...#.#.....#" },
    { ".###.#...##...##...#.###.", "..###...#...#.#.....##.....##.....#.#...#...###.." },
    { "######...##...##...######", "########.....##.....##.....##.....##.....########" },
    { "..#....#...#.#..#.#.#####", "...#......#.....#.#....#.#...#...#..#...#.#######" }
};

static bool letterpixel (char ch, bool big, int x, int y)
{
    const int w = big ? 5 : 3, h = big ? 7 : 5;

    if (x < 0 || y < 0 || x >= w || y >= h)
        return false;
    for (size_t i = 0; i < lengthof(letters); i++)
        if (letters[i].ch == ch)
            return (big ? letters[i].big : letters[i].small)[y * w + x] == '#';
    return false;
}

int PadGlyphSize (bool big)
{
    return big ? 11 : 9;
}

static bool isround (int button)
{
    return button < 4 || button >= 12;      // face buttons and the directional pad
}

// Includes one empty column at the right.
int PadGlyphWidth (byte ch, bool big)
{
    const int size = PadGlyphSize(big);

    return (isround(ch - GLYPH_FIRST) ? size : big ? 15 : 11) + 1;
}

bool PadGlyphPixel (byte ch, bool big, int x, int y, SDL_Color *color)
{
    const int button = ch - GLYPH_FIRST;
    const int style = IN_PadStyle();
    const int size = PadGlyphSize(big), mid = size / 2;
    const int width = PadGlyphWidth(ch, big) - 1;

    if (x < 0 || y < 0 || x >= width || y >= size)
        return false;

    if (button < 4)
    {
        // Colored disc with a letter
        static const SDL_Color *const colors[4] = { &green, &red, &blue, &yellow };
        const int dx = abs(x - mid), dy = abs(y - mid);

        if (dx + dy > mid + mid / 2)
            return false;

        if (style >= PADSTYLE_PS3)
        {
            static const SDL_Color *const shapecolors[4] = { &psblue, &psred, &pspink, &psgreen };
            const int w = big ? 7 : 5;

            *color = black;
            if (x >= 2 && y >= 2 && x < 2 + w && y < 2 + w && shapes[button][big][(y - 2) * w + x - 2] == '#')
                *color = *shapecolors[button];
            return true;
        }

        const int lx = x - (big ? 3 : 3), ly = y - 2;
        const bool lit = letterpixel(names[button][0], big, lx, ly);
        if (style == PADSTYLE_DECK)
            *color = lit ? white : dark;
        else
            *color = lit ? (button == 3 ? black : white) : *colors[button];
        return true;
    }

    if (button >= 12)
    {
        // Cross, the arm of the direction is lit; all of them are for GLYPH_DPAD
        const int arm = big ? 2 : 1;
        const int dx = x - mid, dy = y - mid;

        if (abs(dx) > arm && abs(dy) > arm)
            return false;

        const bool lit = button == 16
            || (button == 12 && dy < -arm) || (button == 13 && dx > arm)
            || (button == 14 && dy > arm) || (button == 15 && dx < -arm);
        const bool center = abs(dx) <= arm && abs(dy) <= arm;
        *color = lit && !center ? light : dark;
        return true;
    }

    // Shoulder buttons, triggers and sticks: light plate with two letters
    if ((x == 0 || x == width - 1) && (y <= 0 || y >= size - 1))
        return false;

    bool ink;
    if (button == 9 && (style >= PADSTYLE_PS4 || style == PADSTYLE_DECK))
    {
        // Options, Menu: three lines
        ink = abs(x - width / 2) <= (big ? 3 : 2) && (y == mid || y == mid - (big ? 3 : 2) || y == mid + (big ? 3 : 2));
    }
    else if (button == 8 && style == PADSTYLE_DECK)
    {
        // View: two windows, one in front of the other
        const int w = big ? 7 : 5, h = big ? 5 : 4;
        const int left = (width - w - 2) / 2, top = (size - h - 2) / 2;
        const int fx = x - left - 2, fy = y - top - 2, bx = x - left, by = y - top;
        const bool front = fx >= 0 && fy >= 0 && fx < w && fy < h;
        const bool frontedge = front && (fx == 0 || fy == 0 || fx == w - 1 || fy == h - 1);
        const bool backedge = bx >= 0 && by >= 0 && bx < w && by < h && (bx == 0 || by == 0 || bx == w - 1 || by == h - 1);
        ink = front ? frontedge : backedge;
    }
    else if (button == 8 && style != PADSTYLE_XBOX)
    {
        // Select, Share, Create
        const char *const name = style == PADSTYLE_PS3 ? "SE" : style == PADSTYLE_PS4 ? "SH" : "CR";
        const int w = big ? 5 : 3, left = (width - 2 * w - 1) / 2;
        ink = letterpixel(name[0], big, x - left, y - 2) || letterpixel(name[1], big, x - left - w - 1, y - 2);
    }
    else if (button == 8 || button == 9)
    {
        // Back and Start: triangles
        const int tip = button == 8 ? x - (width / 2 - 2) : (width / 2 + 2) - x;
        ink = tip >= 0 && tip <= 4 && abs(y - mid) <= tip * 3 / 4;
    }
    else
    {
        const int w = big ? 5 : 3, left = (width - 2 * w - 1) / 2;
        const char *const name = style == PADSTYLE_XBOX ? names[button] : psnames[button];
        ink = letterpixel(name[0], big, x - left, y - 2)
           || letterpixel(name[1], big, x - left - w - 1, y - 2);
    }
    // The menus of the Macintosh are white.
    if (MACGAME)
        *color = ink ? white : dark;
    else
        *color = ink ? black : light;
    return true;
}

// The plaque at the bottom has room for five lines. The keys of the original are plain letters there.
bool PadMiniPixel (byte ch, int x, int y, SDL_Color *color)
{
    // A, B, X, Y and cross, circle, square, triangle
    static const SDL_Color colors[2][4] =
    {
        { { 90, 230, 70, 255 }, { 255, 90, 90, 255 }, { 110, 160, 255, 255 }, { 240, 200, 40, 255 } },
        { psblue, psred, pspink, psgreen }
    };
    const int button = ch - GLYPH_FIRST;

    if (x < 0 || y < 0 || x >= PADMINI_SIZE || y >= PADMINI_SIZE)
        return false;

    if (ch == GLYPH_DPAD)
    {
        *color = light;
        return x == 2 || y == 2;
    }
    const int style = IN_PadStyle();
    const bool letters = style < PADSTYLE_PS3;
    *color = style == PADSTYLE_DECK ? light : colors[!letters][button & 3];
    return letters ? letterpixel(names[button][0], false, x - 1, y) : shapes[button][0][y * PADMINI_SIZE + x] == '#';
}

int PadGlyphIndex (const SDL_Color &color)
{
    // Only a handful of colors is used
    static struct { SDL_Color color; int index; } cache[16];
    static int cached;

    for (int i = 0; i < cached; i++)
        if (!memcmp(&cache[i].color, &color, sizeof(color)))
            return cache[i].index;

    int best = 0, bestdist = INT32_MAX;
    for (int i = 0; i < 255; i++)
    {
        const int r = gamepal[i].r - color.r, g = gamepal[i].g - color.g, b = gamepal[i].b - color.b;
        const int dist = r * r + g * g + b * b;

        if (dist < bestdist)
            best = i, bestdist = dist;
    }
    if (cached < (int) lengthof(cache))
    {
        cache[cached].color = color;
        cache[cached++].index = best;
    }
    return best;
}

void PadGlyphDraw (byte ch, bool big, int x, int y)
{
    SDL_Color color;

    for (int j = 0; j < PadGlyphSize(big); j++)
        for (int i = 0; i < PadGlyphWidth(ch, big); i++)
            if (PadGlyphPixel(ch, big, i, j, &color))
                VWB_Bar(x + i, y + j, 1, 1, PadGlyphIndex(color));
}

static bool isword (char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '\'';
}

// Adds the answers to a question that does not name them. "Press Y to quit" names a keyboard key, on the pad
// A confirms and its Y button does something else.
const char *PadAnswers (bool pad)
{
    return pad ? "\n" PAD_A " Yes   " PAD_B " No" : "\n[Y] Yes   [N] No";
}

void PadPrompt (const char *in, char *out, size_t size, bool pad)
{
    char *const start = out, *const end = out + size - 1;
    bool found = false;

    for (const char *s = in; *s && out < end; s++)
    {
        const bool single = (s == in || !isword(s[-1]) || s[-1] == '\'') && !isword(s[1]);

        if (single && (*s == 'Y' || *s == 'N'))
        {
            found = true;
            *out++ = !pad ? *s : *s == 'Y' ? PAD_A[0] : PAD_B[0];
            if (pad && !strncmp(s + 1, " key", 4))
            {
                out += snprintf(out, end - out + 1, " button");
                if (out > end)
                    out = end;
                s += 4;
            }
            else if (pad && s[1] == '.' && s[2] == '.')
            {
                // "press N...please?" would look too tight next to a round button
                for (; s[1] == '.' && out < end; s++)
                    *out++ = '.';
                if (isword(s[1]) && out < end)
                    *out++ = ' ';
            }
        }
        else
            *out++ = *s;
    }
    *out = '\0';

    if (!found)
        snprintf(out, start + size - out, "%s", PadAnswers(pad));
}
