// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Reads the cartridges of the Super Nintendo version: the finished game of America, Europe and Japan, and the
// beta that was still uncensored. Everything is taken out of the file of the cartridge, also the music, which
// is a list of notes for eight instruments. The screens that only this version has are drawn here too.

#include <limits.h>
#include <math.h>

#include "wl_def.h"
#include "port.h"
#include "burger.h"
#include "pc98.h"
#include "padglyph.h"

extern SDL_Mutex *audioMutex;

// Where the parts are
typedef struct
{
    int titlepalette, title, briefpalette, brief, interpalette, intertiles, palette, view, labels, bar, letters;
    int sounds, floors, songs;
} release_t;

#define DIMMED 0x200                     // behind the palette of the title there is a darker one

static const release_t releases[] =
{
    { 0x83ab4, 0x83eb4, 0x906f4, 0x908f4, 0x9c934, 0x9cb34, 0xa3b54, 0xa3d54, 0xa6054, 0xa63b4, 0xa6ab4, 0xe981e, 0xfc82d, 0xfd7a2 },
    { 0x83ab4, 0x83eb4, 0x906f4, 0x908f4, 0x997f4, 0x999f4, 0xa0a14, 0xa0c14, 0xa2f14, 0xa3274, 0xa3974, 0xe66de, 0xfc82d, 0xfd7a2 },
    { 0x87280, 0x87680, 0x93ec0, 0x940c0, 0xa0100, 0xa0300, 0xa7320, 0xa7520, 0xa9820, 0xa9b80, 0xaa280, 0xec44b, 0xfb82d, 0xfc77b }
};
enum { R_WEST, R_JAPAN, R_BETA };

#define ROMSIZE 0x100000

static std::string romfile;
static std::vector<byte> rom;
static int release;
#define PARTS releases[release]

static int word16 (int place)
{
    return place >= 0 && place + 1 < (int) rom.size () ? rom[place] | rom[place + 1] << 8 : 0;
}

// Reads the file without the header that the copiers of the time put in front
static bool readrom (const std::string &path)
{
    SDL_PathInfo info;

    if (!SDL_GetPathInfo (path.c_str (), &info) || info.type != SDL_PATHTYPE_FILE
        || (info.size != ROMSIZE && info.size != ROMSIZE + 512))
        return false;

    size_t size = 0;
    byte *const data = (byte *) SDL_LoadFile (path.c_str (), &size);
    if (data == NULL)
        return false;
    rom.assign (data + size % 1024, data + size);
    SDL_free (data);

    // The program of the sound chip is the same one in all of them, but not in the same place.
    static const byte driver[] = { 0x20, 0xcd, 0xff, 0xbd, 0xe8, 0x00 };
    for (size_t i = 0; i < lengthof(releases); i++)
        if (!memcmp (&rom[releases[i].sounds + 4], driver, sizeof(driver)) && word16 (releases[i].floors) == 1)
        {
            release = (int) i;
            return true;
        }
    return false;
}

int Snes_Release (const char *path)
{
    return !readrom (path) ? 0 : release == R_BETA ? 1 : release == R_JAPAN ? 3 : 2;
}

bool Snes_Find (const char *dir)
{
    int count = 0;
    bool found = false;
    char **const names = SDL_GlobDirectory (dir, NULL, 0, &count);

    // The beta is the better one if there are both
    for (int i = 0; names && i < count; i++)
    {
        const std::string path = std::string (dir) + "/" + names[i];

        if (readrom (path) && (!found || release == R_BETA))
        {
            romfile = path;
            found = true;
        }
    }
    SDL_free (names);
    return found;
}

// In the data of the program a zero is followed by the number of the zeros.
static std::vector<byte> unzero (int place, size_t size)
{
    std::vector<byte> out;

    while (out.size () < size && place + 1 < (int) rom.size ())
    {
        if (rom[place])
            out.push_back (rom[place++]);
        else
        {
            out.insert (out.end (), rom[place + 1] ? rom[place + 1] : 256, 0);
            place += 2;
        }
    }
    out.resize (size);
    return out;
}

/*
=============================================================================

                                GRAPHICS

=============================================================================
*/

void Snes_Palette (int number, SDL_Color *palette)
{
    const int place = number == P_TITLE + 1 ? PARTS.titlepalette + DIMMED : number == P_TITLE ? PARTS.titlepalette : number == P_BRIEFING ? PARTS.briefpalette
        : number == P_INTERMISSION ? PARTS.interpalette : PARTS.palette;

    for (int i = 0; i < 256; i++)
    {
        const int value = word16 (place + 2 * i);

        palette[i].r = (Uint8) ((value & 31) * 255 / 31);
        palette[i].g = (Uint8) ((value >> 5 & 31) * 255 / 31);
        palette[i].b = (Uint8) ((value >> 10 & 31) * 255 / 31);
        palette[i].a = 255;
    }
}

static bpicture_t blank (int width, int height, byte color, bool masked)
{
    bpicture_t picture;

    picture.width = width;
    picture.height = height;
    picture.pixels.assign (width * height, color);
    if (masked)
        picture.mask.assign (width * height, 0);
    return picture;
}

// A tile has 8x8 pixels of 4 or 8 bits in pairs of planes. The first color of the small ones is transparent.
static void puttile (bpicture_t *out, int left, int top, int place, int bits, int firstcolor)
{
    if (place < 0 || place + 8 * bits > (int) rom.size ())
        return;
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
        {
            int value = 0;

            for (int plane = 0; plane < bits; plane++)
                value |= (rom[place + 2 * y + (plane & 1) + 16 * (plane >> 1)] >> (7 - x) & 1) << plane;
            const int dx = left + x, dy = top + y;
            if (dx < 0 || dy < 0 || dx >= out->width || dy >= out->height || (bits == 4 && value == 0))
                continue;
            out->pixels[dy * out->width + dx] = (byte) (firstcolor + value);
            if (!out->mask.empty ())
                out->mask[dy * out->width + dx] = 1;
        }
}

static void putletter (bpicture_t *out, int left, int top, int letter, int firstcolor)
{
    puttile (out, left, top, PARTS.letters + 32 * (letter - 32), 4, firstcolor);
}

// A button of the controller in the colors of the title picture, returns how much wider than a letter it is
static int putglyph (bpicture_t *out, int left, int top, byte ch)
{
    SDL_Color palette[256], color;

    Snes_Palette (P_TITLE + 1, palette);
    for (int y = 0; y < PadGlyphSize (false); y++)
        for (int x = 0; x < PadGlyphWidth (ch, false); x++)
            if (PadGlyphPixel (ch, false, x, y, &color) && left + x < out->width && top + y < out->height)
                out->pixels[(top + y) * out->width + left + x] = (byte) NearestColor (palette, 256, color.r, color.g, color.b);
    return PadGlyphWidth (ch, false) - 8;
}

static void puttext (bpicture_t *out, int left, int top, const char *text, int firstcolor)
{
    for (; *text; text++, left += 8)
        if ((byte) *text > 32 && (byte) *text < 128)
            putletter (out, left, top, (byte) *text, firstcolor);
        else if (IsPadGlyph (*text))
            left += putglyph (out, left, top - 1, (byte) *text);
}

#define LASTMAP 28                      // the enemies are shown there, too
#define SPRITECOLORS 240                // the last sixteen colors

// Two lines of large letters on a black plate
static bpicture_t plate (const char *text)
{
    bpicture_t small = blank (112, 28, 0, false), large = blank (224, 56, 0, false);

    puttext (&small, (112 - 8 * (int) strlen (text)) / 2, 8, text, SPRITECOLORS);
    for (int y = 0; y < 56; y++)
        for (int x = 0; x < 224; x++)
            large.pixels[y * 224 + x] = small.pixels[y / 2 * 112 + x / 2];
    return large;
}

// The lines over the view when the enemies are shown
bpicture_t Snes_CastText (const char *title, const char *name)
{
    bpicture_t picture = blank (224, 160, 0, true);

    puttext (&picture, 0, 8, title, SPRITECOLORS);
    puttext (&picture, 8, 145, name, SPRITECOLORS);
    return picture;
}

// One line in the middle
bpicture_t Snes_MessageText (const char *text)
{
    bpicture_t picture = blank (224, 8, 0, true);

    puttext (&picture, (224 - 8 * (int) strlen (text)) / 2, 0, text, SPRITECOLORS);
    return picture;
}

bpicture_t Snes_Picture (int number)
{
    switch (number)
    {
        case P_TITLE:
        case P_BRIEFING:
        {
            bpicture_t picture = blank (256, 224, 0, false);
            const int height = number == P_TITLE ? 25 : 24, tiles = number == P_TITLE ? PARTS.title : PARTS.brief;

            // The first tile is an empty one. The Japanese briefing has only letters there.
            if (number == P_TITLE || release != R_JAPAN)
                for (int i = 0; i < 32 * height; i++)
                    puttile (&picture, i % 32 * 8, 16 + i / 32 * 8, tiles + 64 * (i + 1), 8, 0);
            return picture;
        }
        case P_PSYCHED:
            return plate ("Get Psyched!");
        case P_PAUSED:
            return plate ("Paused");
    }
    return blank (0, 0, 0, false);
}

// With the numbers of the Macintosh version, see burgerhud.cpp
bpicture_t Snes_HudShape (int number, int *left, int *top)
{
    if (left)
        *left = *top = 0;
    if (number < 10)
    {
        // Faces with 3x4 tiles, five in a row
        bpicture_t face = blank (24, 32, 0, true);

        for (int i = 0; i < 12; i++)
            puttile (&face, i % 3 * 8, i / 3 * 8, PARTS.letters + 32 * (128 + number / 5 * 64 + number % 5 * 3 + i / 3 * 16 + i % 3), 4, SPRITECOLORS);
        return face;
    }
    if (number < 12 || (number >= 36 && number < 46))
    {
        const int column = number < 12 ? number : number - 36;
        bpicture_t shape = blank (8, 16, 0, true);

        for (int i = 0; i < 2; i++)
            puttile (&shape, 0, 8 * i, PARTS.letters + 32 * (96 + column + 16 * i), 4, SPRITECOLORS);
        return shape;
    }
    if (number < 36)
    {
        // Every weapon has a sheet with four pictures of 64x64.
        const int weapon = (number - 12) / 4, frame = (number - 12) % 4;
        const int sheet = PARTS.letters + 0x2000 * (weapon + 1) + 32 * (frame / 2 * 128 + frame % 2 * 8);
        bpicture_t shape = blank (64, 64, 0, true);

        for (int i = 0; i < 64; i++)
            puttile (&shape, i % 8 * 8, i / 8 * 8, sheet + 32 * (i / 8 * 16 + i % 8), 4, SPRITECOLORS);
        return shape;
    }
    if (number == 46)
    {
        // The background has twice as large pixels. The words are in front of it.
        bpicture_t bar = blank (224, 32, 0, false);

        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 224; x++)
            {
                const int px = x / 2, py = y / 2;
                bar.pixels[y * 224 + x] = rom[PARTS.bar + 64 * (py / 8 * 14 + px / 8) + (py & 7) * 8 + (px & 7)];
            }
        for (int i = 0; i < 27; i++)
        {
            const bool percent = i == 14 || i == 15;

            // The words and the percent sign are one line lower than the places in the table of the numbers.
            puttile (&bar, percent ? 168 : 8 * i, percent ? 13 + 8 * (i - 14) : 1, PARTS.labels + 32 * i, 4, SPRITECOLORS);
        }
        return bar;
    }
    // Small digits for the lives
    bpicture_t digit = blank (8, 8, 0, true);
    putletter (&digit, 0, 0, '0' + (number - 47) % 10, SPRITECOLORS);
    return digit;
}

static void loadsprites (void)
{
    int place = 0x30000;

    for (int number = 1; number < B_GHOST && place + 4 < (int) rom.size (); number++)
    {
        const int bank = place & ~0xffff;
        const int width = (word16 (place) - (place - bank)) / 2;

        if (width < 1 || width > 64)
        {
            // It did not fit into the rest of the bank
            if ((place & 0xffff) < 0xe000)
                return;
            place = bank + 0x10000;
            number--;
            continue;
        }

        bpicture_t &sprite = bdata.sprites[number];
        int last = place + 2 * width - 1;

        sprite = blank (width, 64, 0, true);
        for (int x = 0; x < width; x++)
        {
            int run = bank + word16 (place + 2 * x);

            for (int count = 0; count < 33 && word16 (run) != 0xffff; count++, run += 6)
            {
                const int from = word16 (run) / 2, to = SDL_min (word16 (run + 2) / 2, 64), offset = word16 (run + 4);

                for (int y = from; y < to; y++)
                {
                    const int source = bank + ((offset + y) & 0xffff);

                    if (source >= (int) rom.size ())
                        continue;
                    sprite.pixels[y * width + x] = rom[source];
                    sprite.mask[y * width + x] = 1;
                    last = SDL_max (last, source);
                }
            }
            last = SDL_max (last, run + 1);
        }
        place = last + 1;
    }
}

/*
=============================================================================

                                SOUNDS

The sound chip plays samples with 16 values in 9 bytes. The value of the pitch for its own 32000 Hz is 4096.

=============================================================================
*/

typedef struct { std::vector<Sint16> data; int loop; } sample_t;       // loop -1 = plays once
static std::vector<sample_t> samples;

static sample_t decodesample (int place, int loopplace)
{
    sample_t sample;
    int last = 0, before = 0;

    sample.loop = -1;
    for (; place + 9 <= (int) rom.size (); place += 9)
    {
        const int header = rom[place], shift = header >> 4;

        if (place == loopplace)
            sample.loop = (int) sample.data.size ();
        for (int i = 0; i < 16; i++)
        {
            int value = rom[place + 1 + i / 2] >> (i & 1 ? 0 : 4) & 15;

            value = value > 7 ? value - 16 : value;
            value = shift <= 12 ? (value * (1 << shift)) >> 1 : value < 0 ? -2048 : 0;
            switch (header >> 2 & 3)
            {
                case 1: value += last - last / 16; break;
                case 2: value += last * 2 - last * 3 / 32 - before + before / 16; break;
                case 3: value += last * 2 - last * 13 / 64 - before + before * 3 / 16; break;
            }
            value = (Sint16) (SDL_clamp (value, -32768, 32767) * 2) / 2;
            before = last;
            last = value;
            sample.data.push_back ((Sint16) SDL_clamp (value * 2, -32768, 32767));
        }
        if (header & 1)
        {
            if (!(header & 2))
                sample.loop = -1;
            break;
        }
    }
    return sample;
}

enum { NORMAL = 0x560, LOW = 0x440, HIGH = 0x700, QUIET = 0x30, MIDDLE = 0x40, LOUD = 0x60 };

static void makesound (int number, size_t sample, int pitch, int volume)
{
    const std::vector<Sint16> &data = samples[sample].data;
    bsound_t &sound = bdata.sounds[number];

    sound.rate = 32000 * pitch / 4096;
    sound.fine.resize (data.size ());
    for (size_t i = 0; i < data.size (); i++)
        sound.fine[i] = (Sint16) (data[i] * volume / LOUD * exp (-(double) i / sound.rate / 2.56));
}

static void loadsounds (void)
{
    const int start = PARTS.sounds, length = word16 (start), end = 0x200 + length;

    samples.clear ();
    for (int i = 0; i < 64; i++)
    {
        const int place = word16 (start + 0x404 + 4 * i), loop = word16 (start + 0x406 + 4 * i);

        if (place >= end)
            break;
        samples.push_back (decodesample (start + 4 + place - 0x200, start + 4 + loop - 0x200));
    }

    // The others are loaded into the sound chip when they are played.
    int place = start + 4 + length + 4;
    for (int i = 0; i < (release == R_BETA ? 5 : 6); i++)
    {
        const int first = place;

        samples.push_back (decodesample (first, -1));
        while (place + 9 < (int) rom.size () && !(rom[place] & 1))
            place += 9;
        place += 9;
    }

    static const struct { short sound, sample, beta, pitch, betapitch, volume; } table[] =
    {
        { BS_DOOR, 14, 13, LOW, LOW, MIDDLE }, { BS_GETKEY, 2, 2, HIGH, HIGH, LOUD }, { BS_BONUS, 8, 8, NORMAL, NORMAL, MIDDLE },
        { BS_DOGBARK, 10, 10, HIGH, HIGH, MIDDLE }, { BS_DOGDIE, 18, 10, NORMAL, 0x800, MIDDLE },
        { BS_SIGHT, 12, 12, NORMAL, NORMAL, MIDDLE }, { BS_SIGHT2, 12, 12, 0x5a0, NORMAL, MIDDLE }, { BS_SIGHT3, 12, 12, LOW, LOW, MIDDLE },
        { BS_DIE, 11, 11, NORMAL, NORMAL, MIDDLE }, { BS_DIE2, 11, 11, 0x5a0, NORMAL, MIDDLE },
        { BS_DIEBOSS, 11, 11, LOW, LOW, MIDDLE }, { BS_DIEMUTANT, 11, 11, 0x340, 0x340, MIDDLE },
        { BS_PAIN, 15, 14, NORMAL, NORMAL, MIDDLE }, { BS_GETAMMO, 8, 8, NORMAL, NORMAL, MIDDLE },
        { BS_KNIFE, 21, 18, NORMAL, NORMAL, MIDDLE }, { BS_KNIFEMISS, 21, 18, NORMAL, NORMAL, MIDDLE },
        { BS_PISTOL, 9, 9, NORMAL, NORMAL, MIDDLE }, { BS_BIGGUN, 9, 9, NORMAL, NORMAL, MIDDLE },
        { BS_MACHINEGUN, 9, 9, LOW, LOW, MIDDLE }, { BS_CHAINGUN, 9, 9, HIGH, HIGH, MIDDLE },
        { BS_FLAME, 16, 15, LOW, LOW, MIDDLE }, { BS_ROCKET, 16, 15, HIGH, HIGH, MIDDLE },
        { BS_PUSHWALL, 20, 17, NORMAL, NORMAL, QUIET }, { BS_GUTEN, 24, 12, NORMAL, LOW, LOUD },
        { BS_SHIT, 11, 11, NORMAL, HIGH, MIDDLE }, { BS_HEAL, 8, 8, HIGH, HIGH, LOUD }, { BS_THUMBSUP, 8, 8, LOW, LOW, LOUD },
        { BS_EXTRA, 22, 20, NORMAL, NORMAL, MIDDLE }, { BS_OUCH, 15, 14, LOW, LOW, LOUD }, { BS_OUCH2, 15, 14, LOW, LOW, LOUD },
        { BS_PLAYERDIE, 23, 21, NORMAL, NORMAL, LOUD }, { BS_COMEHERE, 24, 12, NORMAL, LOW, LOUD },
        { BS_OK, 0, 0, LOW, LOW, LOUD }, { BS_MENU, 8, 8, NORMAL, NORMAL, QUIET }, { BS_HITLERSEE, 24, 12, NORMAL, LOW, LOUD },
        { BS_SHITHEAD, 24, 12, NORMAL, LOW, LOUD }, { BS_BOOM, 19, 16, LOW, LOW, MIDDLE },
        { BS_SEEGUARD, 13, 12, NORMAL, NORMAL, MIDDLE }, { BS_SEEOFFICER, 13, 12, 0x5a0, NORMAL, MIDDLE },
        { BS_SEESS, 13, 12, LOW, LOW, MIDDLE }, { BS_SEEUBER, 10, 12, NORMAL, LOW, LOUD },
        { BS_LOCKED, 0, 0, NORMAL, NORMAL, MIDDLE }, { BS_MECHSTEP, 17, 19, NORMAL, NORMAL, MIDDLE }
    };
    for (size_t i = 0; i < lengthof(table); i++)
    {
        const size_t number = release == R_BETA ? table[i].beta : table[i].sample;

        if (number < samples.size ())
            makesound (table[i].sound, number, release == R_BETA ? table[i].betapitch : table[i].pitch, table[i].volume);
    }
}

// Music: a byte has the command (3 bits), the voice (3 bits) and the time until the next one (2 bits).
enum { VOICES = 8 };

static struct
{
    int instrument, velocity;
    const sample_t *sample;             // NULL = silent
    double position, step, rate;
    float volume, fade;
} voices[VOICES];

static int songplace, songstart;        // 0 = no song
static double songtime;                 // in 1/60 s
static int nextevent;

static void noteoff (int voice)
{
    if (voices[voice].sample && voices[voice].fade == 0)
        voices[voice].fade = voices[voice].volume / (0.008f * param_samplerate);
}

static void noteon (int voice, int note)
{
    // The numbers of the instruments are the ones of MIDI, with 128 more for the drums
    static const struct { short number, sample; } instruments[] =
    {
        { 128 + 35, 0 }, { 128 + 36, 0 }, { 128 + 38, 1 }, { 128 + 40, 1 }, { 128 + 42, 2 }, { 128 + 44, 2 }, { 128 + 46, 2 },
        { 17, 3 }, { 68, 4 }, { 75, 5 }, { 57, 6 }, { 36, 7 }
    };
    static const int tables[5] = { 0x1f000, 0x1f0ee, 0x1f1ca, 0x1f2ca, 0x1f3be }, drums[3] = { 0xe21, 0x12c2, 0x1620 };

    for (size_t i = 0; i < lengthof(instruments); i++)
        if (instruments[i].number == voices[voice].instrument)
        {
            const int number = instruments[i].sample;
            const int pitch = (number < 3 ? drums[number] : word16 (tables[number - 3] + 2 * note)) & 0x3fff;

            if (number >= (int) samples.size ())
                return;
            voices[voice].sample = &samples[number];
            voices[voice].position = 0;
            voices[voice].rate = voices[voice].step = pitch / 4096.0 * 32000 / param_samplerate;
            voices[voice].volume = rom[0x1f480 + 0x80 * number + (voices[voice].velocity & 127)] / 24.0f;
            voices[voice].fade = 0;
            return;
        }
    noteoff (voice);
}

static void docommand (bool silent)
{
    const int value = rom[songplace++], voice = value >> 2 & 7;

    if ((value & 3) == 3)
    {
        nextevent += rom[songplace] ? rom[songplace] : 256;
        songplace++;
    }
    else
        nextevent += value & 3;

    switch (value >> 5)
    {
        case 1:
        {
            int note = 0;

            if (voices[voice].instrument & 0x80)
                voices[voice].velocity = rom[songplace++];
            else
            {
                note = rom[songplace++];
                if (note & 0x80)
                    voices[voice].velocity = rom[songplace++];
            }
            if (!silent)
                noteon (voice, note & 0x7f);
            break;
        }
        case 2:
            noteoff (voice);
            break;
        case 3:
            voices[voice].step = voices[voice].rate * (0xe0 + (rom[songplace++] >> 2)) / 256;
            break;
        case 4:
            voices[voice].instrument = rom[songplace++];
            break;
        case 5:
            songplace = songstart;
            songtime = nextevent = 0;
            break;
        case 6:
            if (!silent)
                noteon (voice, 0);
            break;
    }
}

void Snes_MixMusic (Sint16 *out, int frames, int gain)
{
    static const float decay = (float) exp (-1.0 / (2.56 * param_samplerate));

    if (!songplace)
        return;
    for (int i = 0; i < frames; i++)
    {
        float sum = 0;

        for (int count = 0; songtime >= nextevent && songplace + 4 < (int) rom.size () && count < 1000; count++)
            docommand (false);
        songtime += 60.0 / param_samplerate;
        for (int j = 0; j < VOICES; j++)
        {
            if (voices[j].sample == NULL)
                continue;
            const std::vector<Sint16> &data = voices[j].sample->data;
            size_t place = (size_t) voices[j].position;

            if (place + 1 >= data.size ())
            {
                if (voices[j].sample->loop < 0)
                {
                    voices[j].sample = NULL;
                    continue;
                }
                voices[j].position -= data.size () - 1 - voices[j].sample->loop;
                place = (size_t) voices[j].position;
            }
            const float fraction = (float) (voices[j].position - place);
            sum += (data[place] + (data[place + 1] - data[place]) * fraction) * voices[j].volume;
            voices[j].position += voices[j].step;
            voices[j].volume = voices[j].volume * decay - voices[j].fade;
            if (voices[j].volume <= 0)
                voices[j].sample = NULL;
        }
        const int value = (int) SDL_clamp (sum, -32000.0f, 32000.0f) * (gain / 200) / 100;
        out[2 * i] = (Sint16) SDL_clamp (out[2 * i] + value, SDL_MIN_SINT16, SDL_MAX_SINT16);
        out[2 * i + 1] = (Sint16) SDL_clamp (out[2 * i + 1] + value, SDL_MIN_SINT16, SDL_MAX_SINT16);
    }
}

int Snes_MusicPosition (void)
{
    return songplace ? (int) (songtime / 6) : 0;
}

int Snes_StopMusic (void)
{
    SDL_LockMutex (audioMutex);
    const int position = Snes_MusicPosition ();
    songplace = 0;
    memset (voices, 0, sizeof(voices));
    SDL_UnlockMutex (audioMutex);
    return position;
}

// The songs count from 1
void Snes_PlayMusic (int song, int position)
{
    Snes_StopMusic ();
    if (song < 1 || song > 12)
        return;

    const std::vector<byte> table = unzero (PARTS.songs, 48);
    const int start = (table[4 * song - 4] | table[4 * song - 3] << 8 | table[4 * song - 2] << 16) & 0x3fffff;
    if (start < 0x20000 || start + 0x100 > (int) rom.size ())
        return;

    SDL_LockMutex (audioMutex);
    songplace = songstart = start + 1 + rom[start];             // behind the list of the instruments
    songtime = nextevent = 0;
    for (int count = 0; nextevent < position * 6 && count < 100000; count++)
        docommand (true);
    songtime = SDL_max (position * 6, 0);
    SDL_UnlockMutex (audioMutex);
}

/*
=============================================================================

                                LEVELS

=============================================================================
*/

static std::vector<int> mapplaces;

static std::vector<byte> unpack (int place)
{
    std::vector<byte> out;

    if (place < 0 || place + 16 > (int) rom.size ())
        return out;
    const size_t size = word16 (place);
    const int escape = rom[place + 2], bits = rom[place + 3];

    place += 4;
    while (out.size () < size && place + 3 < (int) rom.size ())
    {
        if (rom[place] != escape)
            out.push_back (rom[place++]);
        else if (rom[place + 1] == 0)
        {
            out.push_back ((byte) escape);
            place += 2;
        }
        else
        {
            const int code = word16 (place + 1);
            const size_t back = code >> bits;

            place += 3;
            for (int i = (code & ((1 << bits) - 1)) + 3; i > 0; i--)
                out.push_back (back && back <= out.size () ? out[out.size () - back] : 0);
        }
    }
    return out;
}

bool Snes_LoadMap (int, int map, bmap_t *out)
{
    if (map < 0 || map >= (int) mapplaces.size ())
        return false;
    const std::vector<byte> data = unpack (mapplaces[map]);
    if (data.size () < 4168)
        return false;

    const int count = data[4160] | data[4161] << 8, start = data[4162] | data[4163] << 8;
    if (start > (int) data.size ())
        return false;
    memcpy (out->tiles, &data[0], sizeof(out->tiles));
    memcpy (out->soundareas, &data[4096], sizeof(out->soundareas));
    out->spawns.assign (data.begin () + start, data.end ());
    out->numspawns = count;
    return true;
}

const byte *Snes_StereoTable (void)
{
    static const byte start[] = { 1, 1, 2, 2, 3, 3, 4, 4, 4, 4, 4, 4, 4, 3, 2, 1, 2, 2, 3, 3, 4, 4, 5 };
    static int place = -1;

    if (place < 0)
        place = (int) (std::search (rom.begin (), rom.end (), start, start + sizeof(start)) - rom.begin ());
    return place + 225 <= (int) rom.size () ? &rom[place] : NULL;
}

bool Snes_IsBeta (void)
{
    return release == R_BETA;
}

void Snes_Load (void)
{
    static const byte par[30] =
    {
        12, 15, 12, 12, 21, 21, 21, 18, 30, 39, 35, 48, 24, 27, 36, 27, 60, 30, 24, 21, 27, 36, 39, 66, 48, 33, 54, 42, 30, 24
    };
    static const byte songs[2][30] =
    {
        { 2, 3, 5, 1, 2, 3, 5, 8, 1, 2, 5, 9, 1, 9, 0, 3, 5, 7, 9, 10, 8, 0, 5, 1, 2, 7, 0, 10, 5, 9 },
        { 2, 3, 5, 7, 0, 3, 5, 1, 2, 3, 5, 8, 1, 2, 3, 9, 5, 9, 10, 0, 1, 5, 5, 2, 0, 1, 5, 5, 5, 7 }
    };

    if (!readrom (romfile))
        Quit ("Could not read the Super Nintendo game.");

    const bool beta = release == R_BETA;
    bdata.texturesize = 32;
    bdata.spritesize = 64;
    bdata.ceiling = rom[PARTS.view];
    bdata.floor = rom[PARTS.view + 79];

    // The numbers of the missions, then the places of the levels
    const std::vector<byte> table = unzero (PARTS.floors, 2 * 30 + 4 * 30);
    bepisode_t episode;
    episode.name = beta ? "Beta" : "Wolfenstein 3D";
    episode.songs.push_back (1);
    episode.songs.push_back (5);
    for (int i = 0, floor = 0; i < 30; i++)
    {
        bmapinfo_t info;

        info.scenario = table[2 * i];
        floor = i > 0 && info.scenario == episode.maps.back ().scenario ? floor + 1 : 1;
        info.floor = floor;
        info.par = beta ? 180 : 5 * par[i];
        info.next = i == LASTMAP ? -1 : i == 10 ? 12 : i == 11 ? 8 : i == 29 ? (beta ? 25 : 26) : i + 1;
        info.secret = i == 7 ? 11 : i == (beta ? 24 : 25) ? 29 : info.next;
        episode.maps.push_back (info);
        episode.songs.push_back (songs[beta][i] + 1);
        mapplaces.push_back ((table[60 + 4 * i] | table[61 + 4 * i] << 8 | table[62 + 4 * i] << 16) & 0x3fffff);
    }
    bdata.episodes.push_back (episode);

    for (int i = 0; i < 64; i++)
        bdata.walls[i].assign (rom.begin () + 0x20000 + 1024 * i, rom.begin () + 0x20400 + 1024 * i);
    loadsprites ();
    loadsounds ();
}

/*
=============================================================================

                                SCREENS

=============================================================================
*/

static void show (const bpicture_t &picture)
{
    Burger_Present (picture);
}

static void fadein (int palette)
{
    SDL_Color colors[256];

    Snes_Palette (palette, colors);
    VL_FadeIn (0, 255, colors, 30);
}

// Lines of text in the program, a star ends them
static std::vector<std::string> gettext (const char *first, size_t most)
{
    std::vector<std::string> lines;
    const std::vector<byte>::iterator found = std::search (rom.begin (), rom.end (), first, first + strlen (first));

    if (found == rom.end ())
        return lines;
    const std::vector<byte> data = unzero ((int) (found - rom.begin ()), 1000);
    for (size_t i = 0; i < data.size () && lines.size () < most;)
    {
        const std::string line ((const char *) &data[i]);

        if (line == "*")
            break;
        lines.push_back (line);
        i += line.size () + 1;
    }
    return lines;
}

// The president tells what to do in the next mission, the text moves up in front of him.
void Snes_Briefing (int mission)
{
    static const char *const starts[2][6] =
    {
        { "Blazkowicz, you've", "You never cease", "Your last mission", "You've hit", "The plans, as", "After the blows" },
        { "Blazkowicz, you've", "Your last mission", "You never cease", "You've hit", "The plans, as", "After the blows" }
    };
    static const struct { short tile, width; } japanese[6] = { {0, 30}, {120, 20}, {200, 30}, {320, 27}, {428, 13}, {480, 23} };

    if (mission < 1 || mission > 6)
        return;
    VW_FadeOut ();
    SD_StartMusic (BURGERSONG + 7);

    bpicture_t background = Snes_Picture (P_BRIEFING);
    std::vector<std::string> lines;
    if (release == R_JAPAN)
    {
        const int width = japanese[mission - 1].width;

        for (int i = 0; i < 4 * width; i++)
            puttile (&background, (16 - width / 2 + i % width) * 8, (8 + i / width) * 8,
                     PARTS.brief + 64 * (japanese[mission - 1].tile + i), 8, 0);
        // The text is white. The first one has two dark blue dots in the cartridge that nobody noticed.
        for (size_t i = 0; i < background.pixels.size (); i++)
            if (background.pixels[i] != 24)
                background.pixels[i] = 0;
    }
    else
        lines = gettext (starts[release == R_BETA][mission - 1], 24);

    const int stop = 256 - (28 - (int) lines.size ()) * 4;
    const Uint64 start = SDL_GetTicks ();
    bool faded = true;

    IN_ClearKeysDown ();
    IN_StartAck ();
    for (;;)
    {
        const int moved = SDL_min ((int) ((SDL_GetTicks () - start) * 60 / 1000), stop);
        bpicture_t screen = background;

        for (size_t i = 0; i < lines.size (); i++)
            puttext (&screen, 8, 256 + 8 * (int) i - moved, lines[i].c_str (), 0);
        show (screen);
        if (faded)
        {
            fadein (P_BRIEFING);
            faded = false;
        }
        if (IN_CheckAck ())
            break;
        VL_Delay (8);
    }
    SD_MusicOff ();
    VW_FadeOut ();
    VL_ClearScreen (0);
    IN_ClearKeysDown ();
}

// The numbers of the tiles of the screen between the levels
enum
{
    T_BJ = 64, T_FLOOR = 427, T_COMPLETE = 479, T_TIME = 513, T_ENEMY = 531, T_PAR = 555, T_TREASURE = 571, T_SCORE = 605,
    T_SECRET = 627, T_BONUS = 653, T_PERFECT = 677, T_SPEED = 707, T_OVERALL = 739, T_COLON = 769, T_NUMBERS = 771, T_PERCENT = 811
};
enum { NOCOLOR = 0, TEXT = 16, RED = 32, YELLOW = 64, STONES = 80 };   // first color

typedef struct { int tile, x, y, width, height, color; } part_t;
static std::vector<part_t> parts;
static std::vector<std::string> texts;
static int textrow, textcolumn = 1, breath;
static bool aborted;

static void add (int tile, int x, int y, int width, int height, int color)
{
    // A new number goes over the old one
    for (size_t i = 0; i < parts.size (); i++)
        if (parts[i].x == x && parts[i].y == y)
            parts.erase (parts.begin () + i--);
    const part_t part = { tile, x, y, width, height, color };
    parts.push_back (part);
}

static void removerows (int from, int to)
{
    for (size_t i = 0; i < parts.size (); i++)
        if (parts[i].y >= from && parts[i].y < to)
            parts.erase (parts.begin () + i--);
}

static void addnumber (int number, int x, int y, int digits, bool zeros)
{
    char text[16];

    snprintf (text, sizeof(text), zeros ? "%0*d" : "%*d", digits, number);
    for (int i = 0; text[i]; i++)
        if (text[i] != ' ')
            add (T_NUMBERS + 4 * (text[i] - '0'), x + 2 * i, y, 2, 2, RED);
}

static void drawscreen (void)
{
    bpicture_t screen = blank (256, 224, 0, false);
    const int scroll = (int) (SDL_GetTicks () * 30 / 1000) & 63;

    for (int y = -1; y < 29; y++)
        for (int x = 0; x < 32; x++)
            puttile (&screen, x * 8, y * 8 - (scroll & 7) + 8, PARTS.intertiles + 32 * (((y + 1 + (scroll >> 3)) & 7) * 8 + (x & 7)), 4, STONES);
    if (breath >= 0)
    {
        const int picture = breath == 2 ? 2 : (int) (SDL_GetTicks () / 670 & 1);

        for (int i = 0; i < 121; i++)
            puttile (&screen, 8 + i % 11 * 8, 8 + i / 11 * 8, PARTS.intertiles + 32 * (T_BJ + 121 * picture + i), 4, NOCOLOR);
    }
    for (size_t i = 0; i < parts.size (); i++)
        for (int j = 0; j < parts[i].width * parts[i].height; j++)
            puttile (&screen, (parts[i].x + j % parts[i].width) * 8, (parts[i].y + j / parts[i].width) * 8,
                     PARTS.intertiles + 32 * (parts[i].tile + j), 4, parts[i].color);
    for (size_t i = 0; i < texts.size (); i++)
        puttext (&screen, textcolumn * 8, (textrow + (int) i) * 8, texts[i].c_str (), TEXT);
    show (screen);
}

// Shows the screen for some time (in 1/60 s), or until a key is pressed with 0
static void waitscreen (int time)
{
    const Uint64 end = SDL_GetTicks () + time * 1000 / 60;

    do
    {
        drawscreen ();
        if (IN_CheckAck ())
        {
            aborted = true;
            return;
        }
        VL_Delay (5);
    } while (!time || SDL_GetTicks () < end);
}

static void startscreen (int song)
{
    VW_FadeOut ();
    if (song)
        SD_StartMusic (BURGERSONG + song);
    drawscreen ();
    fadein (P_INTERMISSION);
    aborted = false;
    IN_ClearKeysDown ();
    IN_StartAck ();
}

static void addscore (void)
{
    add (T_SCORE, 3, 24, 11, 2, RED);
    addnumber (gamestate.score % 1000000, 15, 24, 6, true);
}

// The beta gives no extra lives for these points
static void givepoints (int points)
{
    if (release == R_BETA)
        gamestate.score += points;
    else
        Burger_GivePoints (points);
}

static void addratios (const int *ratios)
{
    static const struct { int tile, x, y, width; } titles[3] = { { T_ENEMY, 8, 13, 12 }, { T_TREASURE, 3, 15, 17 }, { T_SECRET, 7, 17, 13 } };
    static const byte order[3] = { 1, 0, 2 };           // treasure is the first one in the Macintosh version

    for (int i = 0; i < 3; i++)
        add (titles[i].tile, titles[i].x, titles[i].y, titles[i].width, 2, RED);
    for (int i = 0; i < 3; i++)
    {
        const int ratio = ratios[order[i]];

        add (T_PERCENT, 26, titles[i].y, 2, 2, RED);
        for (int j = 0; j <= ratio && !aborted; j++)
        {
            addnumber (j, 20, titles[i].y, 3, false);
            if (j % 4 == 0)
                SD_PlaySound ((soundnames) (BURGERSOUND + BS_MENU));
            waitscreen (1);
        }
        addnumber (ratio, 20, titles[i].y, 3, false);
        if (ratio == 100)
        {
            SD_PlaySound ((soundnames) (BURGERSOUND + BS_EXTRA));
            givepoints (10000);
            addscore ();
            if (!aborted)
                waitscreen (60);
        }
    }
    if (ratios[0] + ratios[1] + ratios[2] == 300)
        add (T_PERFECT, 9, 21, 15, 2, YELLOW);
    IN_StartAck ();
    waitscreen (0);
}

static void clearscreen (void)
{
    textcolumn = 1;
    parts.clear ();
    texts.clear ();
    breath = 0;
}

// Of all floors since the start of the game or the password: treasure, enemies and secrets, found and all
static int totals[6];
int snestotaltime;                      // in seconds

static void addtotals (int time)
{
    const int counts[6] = { gamestate.treasurecount, gamestate.treasuretotal, gamestate.killcount, gamestate.killtotal,
                            gamestate.secretcount, gamestate.secrettotal };

    for (int i = 0; i < 6; i++)
        totals[i] += counts[i];
    snestotaltime += time;
}

// At the end of the finished game
static void showoverall (void)
{
    int ratios[3];

    for (int i = 0; i < 3; i++)
        ratios[i] = totals[2 * i + 1] ? SDL_min (totals[2 * i] * 100 / totals[2 * i + 1], 100) : 100;
    clearscreen ();
    breath = 2;
    add (T_OVERALL, 12, 5, 15, 2, YELLOW);
    addscore ();
    startscreen (7);
    addratios (ratios);
    clearscreen ();
    SD_MusicOff ();
    VW_FadeOut ();
}

void Snes_LevelCompleted (const int *ratios, int time, int par, int next)
{
    const bmapinfo_t &info = bdata.episodes[0].maps[gamestate.mapon];

    clearscreen ();
    add (T_FLOOR, 12, 3, 13, 4, RED);
    add (T_COMPLETE, 12, 7, 17, 2, RED);
    addnumber (info.scenario, 26, 3, 1, false);
    addnumber (info.floor, 26, 5, 1, false);
    if (next >= 0)
    {
        Snes_MakePassword (next);
        texts.push_back (std::string ("            Password:") + Snes_Password ());
        textrow = 10;
    }
    addscore ();
    startscreen (5);

    for (int i = 0; i < 2; i++)
    {
        const int seconds = i ? time : par, y = i ? 16 : 14;

        add (i ? T_TIME : T_PAR, i ? 6 : 7, y, i ? 9 : 8, 2, RED);
        addnumber (seconds / 60, 15, y, 2, true);
        add (T_COLON, 19, y, 1, 2, RED);
        addnumber (seconds % 60, 20, y, 2, true);
    }
    if (time < par)
    {
        add (T_SPEED, 5, 21, 12, 2, YELLOW);
        add (T_BONUS, 15, 21, 12, 2, YELLOW);
        for (int bonus = (par - time) * 50; bonus > 0;)
        {
            const int part = aborted ? bonus : SDL_min (bonus, 50);

            givepoints (part);
            bonus -= part;
            addscore ();
            if (!aborted)
            {
                SD_PlaySound ((soundnames) (BURGERSOUND + BS_MENU));
                waitscreen (1);
            }
        }
    }
    if (!aborted)
        waitscreen (200);
    removerows (13, 24);
    aborted = false;
    IN_StartAck ();
    addratios (ratios);
    addtotals (time);
    SD_MusicOff ();
    VW_FadeOut ();
}

// The beta has two times there, 0:10 and the one of the whole game. The titles of the percentages are already over
// them, so only the seconds can be seen. It also has ranks from Private to Admiral, but they never get on the screen.
static void showtotaltime (void)
{
    static const struct { int tile, x, y, width; } titles[3] = { { T_ENEMY, 8, 13, 12 }, { T_TREASURE, 3, 15, 17 }, { T_SECRET, 7, 17, 13 } };

    clearscreen ();
    breath = 2;
    add (T_OVERALL, 12, 5, 15, 2, YELLOW);
    addscore ();
    startscreen (7);
    for (int i = 0; i < 3; i++)
        add (titles[i].tile, titles[i].x, titles[i].y, titles[i].width, 2, RED);
    addnumber (10, 20, 14, 2, true);
    addnumber (snestotaltime % 60, 20, 16, 2, true);
    waitscreen (0);
    clearscreen ();
    SD_MusicOff ();
    VW_FadeOut ();
}

// The end of the game: all enemies, then the people who made it
static bool creditscreen (void)
{
    static const char first[] = "        Wolfenstein 3-D";
    const std::vector<byte>::iterator place = std::search (rom.begin (), rom.end (), first, first + strlen (first));
    const int bank = (int) (place - rom.begin ()) & ~0xffff;
    int address = (int) (place - rom.begin ()) & 0xffff;

    if (place == rom.end ())
        return false;
    clearscreen ();
    breath = -1;
    textrow = 0;
    texts.assign (28, "");

    // The text is in the program itself, and the commands before it have the row and the column of every line:
    // push the place of the text, the row, the column and the color. The first row is 2.
    const int commands = bank + SDL_max (address - 0x200, 0), end = bank + address;
    for (int row = 2; ; row = -1)
    {
        const byte push[6] = { 0xf4, 0xc0, 0x00, 0xf4, (byte) address, (byte) (address >> 8) };
        const std::vector<byte>::iterator found = std::search (rom.begin () + commands, rom.begin () + end, push, push + 6);

        if (found == rom.begin () + end)
            break;
        const byte *next = &found[6];
        if (row < 0)
        {
            row = next[1];
            next += 3;
        }
        else
            next++;
        const char *const text = (const char *) &rom[bank + address];
        if (row < (int) texts.size ())
            texts[row] = std::string (next[1] & 31, ' ') + text;
        address += (int) strlen (text) + 1;
    }
    textcolumn = 0;
    if (release == R_BETA)
        startscreen (0);
    else
        startscreen (11);
    return true;
}

// At the end of the game: the enemies and the people who made it
void Snes_Credits (void)
{
    const bool beta = release == R_BETA;
    std::vector<std::string> names;

    if (beta)
        showtotaltime ();
    else
        showoverall ();
    if (release != R_JAPAN && !beta)
        names = gettext ("GUARD", 12);

    // They stand where the last level begins, with the status bar of the player
    gamestate.mapon = LASTMAP;
    SetupGameLevel ();
    SD_StartMusic (BURGERSONG + Burger_Song ());
    DrawPlayScreen ();
    Burger_Cast (names, beta ? "  MEET THE CAST! (USE PAD)" : "       MEET THE CAST!", beta);
    SD_MusicOff ();
    VW_FadeOut ();
    if (!creditscreen ())
        return;
    waitscreen (0);
    clearscreen ();
    SD_MusicOff ();
    VW_FadeOut ();
    IN_ClearKeysDown ();
}

// Between the demos, returns true if a key was pressed
bool Snes_CreditsPage (void)
{
    if (!creditscreen ())
        return false;
    waitscreen (400);
    clearscreen ();
    VW_FadeOut ();
    IN_ClearKeysDown ();
    return aborted;
}

/*
=============================================================================

                              HIDDEN SCREENS

They open on the title picture with Select and Up, Right or Down. In the finished game R was held while the
console was switched on, here it is held together with them. The beta does not need it.

=============================================================================
*/

enum { J_A = 1 << 0, J_B = 1 << 1, J_Y = 1 << 2, J_X = 1 << 3, J_L = 1 << 4 | 1 << 6, J_R = 1 << 5 | 1 << 7, J_SELECT = 1 << 8, J_START = 1 << 9,
       J_UP = 1 << 12, J_RIGHT = 1 << 13, J_DOWN = 1 << 14, J_LEFT = 1 << 15 };

static bool typing;                     // the letters of the keyboard are for a password

// A and B by their letters, X and Y where they are on the controller of the console, and the same ones on the keyboard
static int buttons (void)
{
    static const struct { ScanCode key; int button; } keys[] =
    {
        { sc_Enter, J_A }, { sc_Space, J_A }, { sc_B, J_B }, { sc_X, J_X }, { sc_Y, J_Y }, { sc_R, J_R }, { sc_Tab, J_SELECT },
        { sc_Escape, J_START }, { sc_UpArrow, J_UP }, { sc_RightArrow, J_RIGHT }, { sc_DownArrow, J_DOWN }, { sc_LeftArrow, J_LEFT },
        { sc_BackSpace, J_L }
    };

    IN_ProcessEvents ();
    int result = IN_JoyButtons ();
    for (size_t i = 0; i < lengthof(keys); i++)
        if (Keyboard[keys[i].key] && !(typing && keys[i].button & (J_B | J_X | J_Y | J_R)))
            result |= keys[i].button;

    // The left stick does the same as the directional pad
    int x, y;
    IN_GetJoyDelta (&x, &y);
    result |= x < -64 ? J_LEFT : x > 64 ? J_RIGHT : y < -64 ? J_UP : y > 64 ? J_DOWN : 0;
    return result;
}

// -1 and 1 = another enemy, 2 = enough
int Snes_CastButton (void)
{
    const int now = buttons ();

    return now & (J_A | J_B | J_START) ? 2 : now & (J_LEFT | J_L) ? -1 : now & (J_RIGHT | J_R) ? 1 : 0;
}

static void waitup (void)
{
    while (buttons ())
        VL_Delay (5);
}

static const char passletters[] = "BCDFHJKLMNPQRSTV";

typedef struct { int row, column; const char *text; } line_t;
typedef struct { int left, top, width, height; } grid_t;

// Moves the two halves of a bullet over the list, returns the button that was pressed: A takes a place, B and Start go
// back and are J_START here. Some lists have more buttons.
static int gridselect (const std::vector<line_t> &lines, const grid_t &grid, int *choice, int more)
{
    static const int STEPX = 24, STEPY = 16;
    bpicture_t background = Snes_Picture (P_TITLE);
    double x = grid.left + *choice % grid.width * STEPX, y = grid.top + *choice / grid.width * STEPY;
    Uint64 last = SDL_GetTicks ();
    int held = ~0;

    for (size_t i = 0; i < lines.size (); i++)
        puttext (&background, lines[i].column * 8, lines[i].row * 8, lines[i].text, 0);

    for (;;)
    {
        const double goalx = grid.left + *choice % grid.width * STEPX, goaly = grid.top + *choice / grid.width * STEPY;
        const Uint64 now = SDL_GetTicks ();
        const double step = (now - last) * 0.12;                // two pixels in 1/60 s
        const int frame = now / 267 & 1 ? 16 : 0;
        bpicture_t screen = background;

        last = now;
        if (y != goaly)
            y += SDL_clamp (goaly - y, -step, step);
        else if (x != goalx)
            x += SDL_clamp (goalx - x, -step, step);
        for (int i = 0; i < 2; i++)
            puttile (&screen, (int) x + 8 * i, (int) y + 1, PARTS.letters + 32 * (0x6e + i + frame), 4, SPRITECOLORS);
        show (screen);
        if (screenfaded)
            fadein (P_TITLE + 1);

        if (typing)
            for (char letter = IN_TypedLetter (); letter; letter = IN_TypedLetter ())
                if (const char *const place = strchr (passletters, letter))
                {
                    *choice = (int) (place - passletters);
                    return J_A;
                }
        const int down = buttons (), pressed = down & ~held;
        held = down;
        if (x == goalx && y == goaly)
        {
            if (down & J_UP && *choice >= grid.width)
                *choice -= grid.width;
            else if (down & J_DOWN && *choice + grid.width < grid.width * grid.height)
                *choice += grid.width;
            else if (down & J_LEFT && *choice % grid.width > 0)
                --*choice;
            else if (down & J_RIGHT && *choice % grid.width < grid.width - 1)
                ++*choice;
        }
        if (pressed & (J_B | J_START))
            return J_START;
        if (pressed & (J_A | more))
            return pressed;
        VL_Delay (5);
    }
}

// -1 = back
static int chooselevel (void)
{
    static const char *const names[2][5] =
    {
        { "11 12 1B 21 22 23", "2B 31 32 33 3B 3S", "41 42 43 44 4B 51", "52 53 54 55 5B 61", "62 63 64 65 6B 6S" },
        { "00 01 02 03 04 05", "06 07 08 09 10 11", "12 13 14 15 16 17", "18 19 20 21 22 23", "24 25 26 27 28 29" }
    };
    static const grid_t grid = { 56, 84, 6, 5 };
    std::vector<line_t> lines = { { 7, 9, "Select Level" } };
    int choice = 0;

    for (int i = 0; i < 5; i++)
        lines.push_back ({ 10 + 2 * i, 7, names[release == R_BETA][i] });
    const int button = gridselect (lines, grid, &choice, 0);
    waitup ();
    VW_FadeOut ();
    return button & J_START ? -1 : choice;
}

static void soundtest (void)
{
    static const grid_t grid = { 32, 52, 8, 8 };
    std::vector<line_t> lines = { { 4, 10, "SoundTest" } };
    char rows[8][32];
    int choice = 0;

    for (int i = 0; i < 8; i++)
    {
        rows[i][0] = 0;
        for (int j = 0; j < 8; j++)
            snprintf (rows[i] + 3 * j, 4, "%02d ", 8 * i + j);
        lines.push_back ({ 6 + 2 * i, 4, rows[i] });
    }
    SD_MusicOff ();
    for (;;)
    {
        const int button = gridselect (lines, grid, &choice, J_X | J_Y);

        if (button & J_START)
            break;
        if (choice >= (int) samples.size ())
            continue;
        // X is higher and Y is lower
        makesound (BS_TEST, choice, button & J_X ? HIGH : button & J_Y ? LOW : NORMAL, MIDDLE);
        SD_ReplaceSound (BS_TEST);
        SD_PlaySound ((soundnames) (BURGERSOUND + BS_TEST));
    }
    SD_StopSound ();
    waitup ();
    VW_FadeOut ();
}

static void musictest (void)
{
    static const grid_t grid = { 80, 40, 1, 11 };
    std::vector<line_t> lines = { { 3, 10, "MusicTest" } };
    char rows[11][12];
    int choice = 0;

    for (int i = 0; i < 11; i++)
    {
        snprintf (rows[i], sizeof(rows[i]), "Song %d", i);
        lines.push_back ({ 5 + 2 * i, 12, rows[i] });
    }
    SD_MusicOff ();
    for (;;)
    {
        const int button = gridselect (lines, grid, &choice, J_SELECT);

        if (button & J_START)
            break;
        SD_MusicOff ();
        if (!(button & J_SELECT))
            SD_StartMusic (BURGERSONG + choice + 1);
    }
    SD_MusicOff ();
    waitup ();
    VW_FadeOut ();
}

/*
=============================================================================

                                PASSWORDS

The cartridge cannot save games. It shows a password after every floor instead, with the next floor, the lives, the
ammo and the weapons. The beta has five letters and forgets the weapons. The last letters are for checking.

=============================================================================
*/

static char password[8];                // of this floor
typedef struct { int map, lives, ammo, weapons; char text[8]; } entered_t;
static entered_t entered;
enum { PW_CHAINGUN = 1, PW_MACHINEGUN = 2, PW_FLAMETHROWER = 4, PW_LAUNCHER = 8 };

static int passlength (void)
{
    return release == R_BETA ? 5 : 6;
}

static int passmask (int number)
{
    return "NEXT!!"[number] & 15;
}

// Calculates the letters at the end from the ones before them
static void checkletters (int *parts)
{
    const int all = parts[0] ^ parts[1] ^ parts[2] ^ parts[3];

    parts[4] = release == R_BETA ? all : (parts[4] & 8) | (all & 7);
    parts[5] = (parts[5] & 8) | ((parts[0] + parts[1] + parts[2] + parts[3]) & 7);
}

void Snes_MakePassword (int map)
{
    const int lives = SDL_min (gamestate.lives + 1, 9), ammo = SDL_min (gamestate.ammo, 99);
    int parts[6] = { map >> 1, (map & 1) << 3 | lives >> 1, (lives & 1) << 3 | ammo >> 4, 0, 0, 0 };

    if (release == R_BETA)
        parts[3] = ammo & 15;
    else
    {
        parts[3] = (ammo >> 2 & 3) << 2 | (bstate.machinegun || bstate.flamethrower || bstate.launcher ? 2 : 0) | (bstate.chaingun ? 1 : 0);
        parts[4] = bstate.flamethrower ? 8 : 0;
        parts[5] = bstate.launcher ? 8 : 0;
    }
    checkletters (parts);
    for (int i = 0; i < passlength (); i++)
        password[i] = passletters[(parts[i] ^ passmask (i)) & 15];
    password[passlength ()] = 0;
}

static bool readpassword (const char *text)
{
    entered_t found;
    int parts[6] = { 0 }, right[6];

    for (int i = 0; i < passlength (); i++)
        parts[i] = (int) (strchr (passletters, text[i]) - passletters) ^ passmask (i);
    memcpy (right, parts, sizeof(right));
    checkletters (right);
    if (right[4] != parts[4] || (release != R_BETA && right[5] != parts[5]))
        return false;

    found.map = parts[0] << 1 | parts[1] >> 3;
    found.lives = (parts[1] & 7) << 1 | parts[2] >> 3;
    found.ammo = (parts[2] & 7) << 4 | (release == R_BETA ? parts[3] : parts[3] & 12);
    found.weapons = release == R_BETA ? 0 : (parts[3] & 3) | (parts[4] & 8) >> 1 | (parts[5] & 8);
    if (found.map >= (int) bdata.episodes[0].maps.size () || found.lives > 9 || found.ammo > 99)
        return false;
    snprintf (found.text, sizeof(found.text), "%s", text);
    entered = found;
    return true;
}

// Returns true if the letters are right, otherwise the one from before stays
bool Snes_EnterPassword (void)
{
    static const grid_t grid = { 84, 84, 4, 4 };
    char letters[8] = "";
    int count = 0, choice = 0;
    bool right = false;

    typing = true;
    while (IN_TypedLetter ()) {}
    for (;;)
    {
        const bool pad = IN_PadActive ();
        std::string text = std::string ("Enter Password: ") + letters;
        text.resize (16 + passlength (), '_');
        std::vector<line_t> lines =
        {
            { 7, 6, text.c_str () }, { 10, 11, "B  C  D  F" }, { 12, 11, "H  J  K  L" }, { 14, 11, "M  N  P  Q" }, { 16, 11, "R  S  T  V" },
            { 21, 6, pad ? "\xe4: delete" : "Backspace: delete" },
            { 23, 6, pad ? "\xe1: back" : "Esc: back" }
        };

        if (count == passlength ())
        {
            right = readpassword (letters);
            if (!right)
            {
                lines.resize (5);
                lines.push_back ({ 20, 7, "Invalid password" });
                bpicture_t screen = Snes_Picture (P_TITLE);
                for (size_t i = 0; i < lines.size (); i++)
                    puttext (&screen, lines[i].column * 8, lines[i].row * 8, lines[i].text, 0);
                show (screen);
                waitup ();
                IN_ClearKeysDown ();
                IN_Ack ();
            }
            break;
        }

        const int button = gridselect (lines, grid, &choice, J_L);
        if (button & J_START)
            break;
        if (button & J_L)
        {
            if (count > 0)
                letters[--count] = 0;
        }
        else
            letters[count++] = passletters[choice];
    }
    waitup ();
    typing = false;
    VW_FadeOut ();
    IN_ClearKeysDown ();
    return right;
}

const char *Snes_EnteredPassword (void)
{
    return entered.text;
}

// After the new game was set up
void Snes_UsePassword (void)
{
    static const int weapons[] = { wp_machinegun, wp_launcher, wp_flamethrower, wp_chaingun };

    gamestate.mapon = (short) entered.map;
    gamestate.lives = (short) SDL_max (entered.lives - 1, 0);
    gamestate.ammo = (short) entered.ammo;
    bstate.machinegun = (entered.weapons & PW_MACHINEGUN) != 0;
    bstate.chaingun = (entered.weapons & PW_CHAINGUN) != 0;
    bstate.flamethrower = (entered.weapons & PW_FLAMETHROWER) != 0;
    bstate.launcher = (entered.weapons & PW_LAUNCHER) != 0;
    bstate.gas = bstate.flamethrower ? 30 : 0;
    bstate.missiles = bstate.launcher ? 10 : 0;

    const int have[] = { bstate.machinegun, bstate.launcher, bstate.flamethrower, bstate.chaingun };
    for (size_t i = 0; i < lengthof(weapons); i++)
        if (have[i])
        {
            gamestate.weapon = gamestate.chosenweapon = gamestate.bestweapon = (weapontype) weapons[i];
            bstate.nextweapon = weapons[i];
        }
    memcpy (password, entered.text, sizeof(password));
}

const char *Snes_Password (void)
{
    return password[0] ? password : "-NONE-";
}

void Snes_ForgetPassword (void)
{
    password[0] = 0;
    memset (totals, 0, sizeof(totals));
    snestotaltime = 0;
}

void Snes_SavePassword (FILE *file)
{
    fwrite (password, sizeof(password), 1, file);
    fwrite (totals, sizeof(totals), 1, file);
}

// Games that were saved without it are fine too
void Snes_LoadPassword (FILE *file)
{
    char old[sizeof(password)];
    int oldtotals[6];

    Snes_ForgetPassword ();
    if (fread (old, sizeof(old), 1, file) == 1 && old[sizeof(old) - 1] == 0 && strspn (old, passletters) == strlen (old))
        memcpy (password, old, sizeof(password));
    if (fread (oldtotals, sizeof(oldtotals), 1, file) == 1)
        memcpy (totals, oldtotals, sizeof(totals));
}

/*
=============================================================================

                                START

The logos of id Software on a ball, only in the finished cartridges.

=============================================================================
*/

void Snes_Intro (void)
{
    enum { BALLTABLE = 0x820bb, LOGOS = 0x82ab3, RADIUS = 40, LEFT = 48, TOP = 15, FRAMES = 128, FRAMETIME = 86 };
    static const char first[] = "Copyright 1993 Imagineer", last[] = "under license from Id Software";
    const std::vector<byte>::iterator place = std::search (rom.begin (), rom.end (), last, last + strlen (last));

    if (release == R_BETA || rom.size () < LOGOS + 64 * 64)
        return;

    bpicture_t background = blank (256, 224, 0, false);
    std::vector<byte>::iterator line = std::find_end (rom.begin (), place, first, first + strlen (first));
    for (int i = 0; i < (release == R_JAPAN ? 3 : 4) && line != place + 80 && place != rom.end (); i++)
    {
        const std::string text ((const char *) &*line);

        puttext (&background, i < 2 ? 4 : 8, (23 + i) * 8 - (release == R_JAPAN ? 3 : 6), text.c_str (), SPRITECOLORS);
        line += text.size () + 1;
    }

    VW_FadeOut ();
    const Uint64 start = SDL_GetTicks ();
    IN_StartAck ();
    for (;;)
    {
        // The pictures are 64 pixels wide and the ball turns by one of them at a time, here with three more bits
        const int time = (int) (SDL_GetTicks () - start);
        const int turned = port_smooth ? time * 8 / FRAMETIME : time / FRAMETIME * 8;
        const byte *table = &rom[BALLTABLE];
        bpicture_t screen = background;

        for (int y = 0; y < RADIUS; y++)
        {
            for (int x = 0; *table != 0xff; x++, table += 2)
                for (int part = 0; part < 4; part++)
                {
                    const bool left = part & 1, up = part & 2;
                    const int fromx = (turned + 256 + 8 + (left ? -table[0] : table[0])) >> 3 & 63;
                    const int fromy = (turned + 256 + 8 + (up ? -table[1] : table[1])) >> 3 & 63;
                    const int column = LEFT + 2 * (left ? RADIUS - 1 - x : RADIUS + x), row = TOP + 2 * (up ? RADIUS - 1 - y : RADIUS + y);
                    const byte color = rom[LOGOS + 64 * fromy + fromx];

                    for (int i = 0; i < 4; i++)
                        screen.pixels[(row + (i >> 1)) * 256 + column + (i & 1)] = color;
                }
            table++;
        }
        show (screen);
        if (screenfaded)
            fadein (0);
        if (time >= FRAMES * FRAMETIME || IN_CheckAck ())
            break;
        VL_Delay (5);
    }
    VW_FadeOut ();
    IN_ClearKeysDown ();
}

// Returns false if nothing was pressed for some time.
bool Snes_Title (void)
{
    if (!screenfaded)
        VW_FadeOut ();                          // it has other colors than the game

    Uint64 end = SDL_GetTicks () + 5000;
    int held = ~0;
    bool ready = false;

    while (SDL_GetTicks () < end)
    {
        if (screenfaded)
        {
            show (Snes_Picture (P_TITLE));
            fadein (P_TITLE);
            IN_StartAck ();
        }
        const int down = buttons (), wait = J_R | J_SELECT;

        // R was held while the console was switched on, here it counts from the title picture on
        ready |= release == R_BETA || down & J_R;

        if (down & J_SELECT && ready && down & (J_UP | J_RIGHT | J_DOWN))
        {
            VW_FadeOut ();
            if (down & J_UP)
            {
                const int level = chooselevel ();

                if (level < 0)
                {
                    end = SDL_GetTicks () + 5000;
                    held = ~0;
                    continue;
                }
                NewGame (gd_easy, 0);
                gamestate.mapon = (short) level;
                return true;
            }
            if (down & J_RIGHT)
                musictest ();
            else
                soundtest ();
            StartCPMusic (INTROSONG);
            end = SDL_GetTicks () + 5000;
            held = ~0;
            continue;
        }
        // R only gets the hidden screens ready, Select alone counts when it is released
        if (release != R_BETA && held != ~0 && held & ~down & J_R)
        {
            IN_StartAck ();
            end = SDL_GetTicks () + 5000;
        }
        if (down & ~held & ~wait || (held != ~0 && held & ~down & (release == R_BETA ? wait : J_SELECT))
            || (!((down | held) & wait) && !Keyboard[sc_B] && IN_CheckAck ()))
        {
            VW_FadeOut ();
            return true;
        }
        held = down;
        VL_Delay (5);
    }
    VW_FadeOut ();
    return false;
}

// The demos are at the same place in all finished cartridges. The beta has only one.
const byte *Snes_DemoData (int number)
{
    const size_t place = release != R_BETA ? 0xe000 + 0x1000 * number : 0x86153;

    return (release == R_BETA && number > 0) || rom.size () < place + 0x2000 ? NULL : &rom[place];
}
