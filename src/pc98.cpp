// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// The Japanese version for the PC-98 has no Japanese letters, its screens are pictures in a second file.
// The rows of these pictures become labels here, and the menus of the port print a label wherever the
// original has a Japanese text for the English one. Everything else, the settings of the port for example,
// is printed in English with the Latin letters of the pictures, see thinfont.h.

#include <string>
#include <sys/stat.h>

#include "wl_def.h"
#include "padglyph.h"
#include "pc98.h"
#include "datadir.h"
#include "thinfont.h"

#define FIRSTPICTURE 3
#define NUMPICTURES  130
#define LINEHEIGHT   13
#define BASELINE     10

typedef struct
{
    int width, height;
    byte *pixels;               // in four planes, NULL until it is needed
} picture_t;

static byte *archive;
static size_t archivesize;
static int32_t offsets[FIRSTPICTURE + NUMPICTURES + 1];
static huffnode tree[256];
static picture_t pictures[NUMPICTURES];
fontstruct *pc98fonts[3];

// Where the text is in the pictures. The last row of a line of kanji is one below the base line of the letters.
typedef struct
{
    short picture, left, top, width, height;
    bool latin;
} label_t;

enum
{
    L_FIRST = 32,               // no zero and no line feed
    L_NEWGAME = L_FIRST, L_SOUND, L_CONTROL, L_LOADGAME, L_SAVEGAME, L_CHANGEVIEW, L_READTHIS, L_VIEWSCORES,
    L_BACKTODEMO, L_QUIT, L_ENDGAME, L_BACKTOGAME,
    L_WHICHEPISODE, L_EPISODES, L_EPISODENAMES = L_EPISODES + 6, L_HOWTOUGH = L_EPISODENAMES + 6, L_SKILLS,
    L_NONE = L_SKILLS + 4, L_SPEAKER, L_ADLIB, L_DISNEY, L_BLASTER,
    L_MOUSE, L_JOYPAD, L_SENSITIVITY, L_CUSTOMIZE,
    L_ADJUST, L_SLOW, L_FAST,
    L_CUSTOMMOUSE, L_CUSTOMPAD, L_CUSTOMKEYS, L_RUN, L_OPEN, L_FIRE, L_STRAFE, L_LEFT, L_RIGHT, L_FORWARD, L_BACKWARD,
    L_SIZE, L_SIZEPAD, L_ACCEPT, L_ACCEPTPAD, L_CANCEL, L_CANCELPAD,
    L_REALLYQUIT, L_REALLYEND, L_LOADING, L_CURRENT1, L_CURRENT2, L_SAVED1, L_SAVED2, L_SAVED3,
    L_LAST
};

static const label_t labels[L_LAST - L_FIRST] =
{
    {112, 100, 57, 64, 9, true}, {112, 100, 69, 70, 11, false}, {112, 100, 82, 94, 11, false}, {112, 100, 96, 66, 9, true},
    {112, 100, 109, 66, 9, true}, {112, 100, 121, 83, 11, false}, {112, 100, 135, 70, 11, false},
    {112, 100, 147, 83, 11, false}, {112, 100, 160, 66, 11, false}, {112, 100, 174, 30, 11, true},
    {48, 4, 4, 58, 9, true}, {50, 3, 0, 67, 11, false},
    {115, 131, 4, 70, 11, false},
    {115, 100, 24, 67, 10, false}, {115, 100, 50, 67, 10, false}, {115, 100, 76, 67, 10, false},
    {115, 100, 102, 68, 10, false}, {115, 100, 127, 67, 10, false}, {115, 100, 154, 67, 10, false},
    {115, 100, 34, 178, 11, false}, {115, 100, 61, 130, 11, false}, {115, 100, 87, 66, 11, false},
    {115, 100, 113, 47, 11, false}, {115, 100, 138, 59, 11, false}, {115, 100, 165, 23, 11, false},
    {114, 111, 69, 94, 11, false},
    {114, 74, 100, 70, 11, false}, {114, 75, 114, 70, 10, false}, {114, 75, 126, 140, 10, false}, {114, 74, 138, 78, 11, false},
    {113, 100, 20, 22, 10, false}, {113, 100, 33, 81, 11, false}, {113, 100, 47, 178, 10, true},
    {113, 100, 99, 180, 10, true}, {113, 100, 112, 121, 10, true},
    {118, 80, 70, 71, 11, false}, {118, 80, 110, 106, 11, false}, {118, 80, 123, 83, 11, false}, {118, 80, 135, 119, 11, false},
    {111, 120, 83, 82, 11, false}, {111, 25, 96, 22, 11, false}, {111, 274, 96, 22, 11, false},
    {117, 142, 49, 32, 10, false}, {117, 70, 87, 180, 10, false}, {117, 128, 126, 60, 10, false},
    {117, 60, 61, 26, 11, false}, {117, 118, 61, 38, 11, false}, {117, 178, 61, 26, 11, false}, {117, 238, 61, 48, 11, false},
    {117, 60, 166, 16, 11, false}, {117, 120, 166, 16, 11, false}, {117, 178, 166, 28, 11, false}, {117, 236, 166, 28, 11, false},
    {116, 46, 160, 226, 11, false}, {116, 119, 160, 153, 11, false}, {116, 119, 174, 73, 11, false}, {116, 158, 174, 34, 11, false},
    {116, 111, 187, 92, 11, false}, {116, 132, 187, 71, 11, false},
    {42, 31, 19, 150, 11, false}, {43, 36, 11, 142, 11, false}, {44, 44, 9, 71, 11, false},
    {45, 9, 6, 189, 11, false}, {45, 10, 18, 187, 11, false},
    {46, 12, 8, 190, 11, false}, {46, 13, 20, 188, 11, false}, {46, 12, 32, 20, 10, false}
};

typedef struct
{
    const char *english;
    std::string japanese;
} text_t;

static std::string label (int number)
{
    return std::string (1, (char) LABELMARK) + (char) number;
}

static const text_t *texts (size_t *count)
{
    static const text_t list[] =
    {
        {STR_NG, label (L_NEWGAME)}, {STR_SD, label (L_SOUND)}, {STR_CL, label (L_CONTROL)}, {STR_LG, label (L_LOADGAME)},
        {STR_SG, label (L_SAVEGAME)}, {STR_CV, label (L_CHANGEVIEW)}, {"Read This!", label (L_READTHIS)},
        {STR_VS, label (L_VIEWSCORES)}, {STR_BD, label (L_BACKTODEMO)}, {STR_QT, label (L_QUIT)},
        {STR_EG, label (L_ENDGAME)}, {"Back to " STR_GAME, label (L_BACKTOGAME)},
        {"Which episode to play?", label (L_WHICHEPISODE)},
        {"Episode 1\n" "Escape from Wolfenstein", label (L_EPISODES) + "\n" + label (L_EPISODENAMES)},
        {"Episode 2\n" "Operation: Eisenfaust", label (L_EPISODES + 1) + "\n" + label (L_EPISODENAMES + 1)},
        {"Episode 3\n" "Die, Fuhrer, Die!", label (L_EPISODES + 2) + "\n" + label (L_EPISODENAMES + 2)},
        {"Episode 4\n" "A Dark Secret", label (L_EPISODES + 3) + "\n" + label (L_EPISODENAMES + 3)},
        {"Episode 5\n" "Trail of the Madman", label (L_EPISODES + 4) + "\n" + label (L_EPISODENAMES + 4)},
        {"Episode 6\n" "Confrontation", label (L_EPISODES + 5) + "\n" + label (L_EPISODENAMES + 5)},
        {"How tough are you?", label (L_HOWTOUGH)}, {STR_DADDY, label (L_SKILLS)}, {STR_HURTME, label (L_SKILLS + 1)},
        {STR_BRINGEM, label (L_SKILLS + 2)}, {STR_DEATH, label (L_SKILLS + 3)},
        {STR_NONE, label (L_NONE)}, {STR_PC, label (L_SPEAKER)}, {STR_ALSB, label (L_ADLIB)},
        {STR_DISNEY, label (L_DISNEY)}, {STR_SB, label (L_BLASTER)},
        {STR_MOUSEEN, label (L_MOUSE)}, {STR_JOYEN, label (L_JOYPAD)}, {STR_SENS, label (L_SENSITIVITY)},
        {"Customize Keyboard", label (L_CUSTOMIZE)},
        {"Horizontal Sensitivity", label (L_ADJUST)}, {STR_SLOW, label (L_SLOW)}, {STR_FAST, label (L_FAST)},
        {"Mouse", label (L_CUSTOMMOUSE)}, {"Controller", label (L_CUSTOMPAD)}, {"Keyboard", label (L_CUSTOMKEYS)},
        {STR_CRUN, label (L_RUN)}, {STR_COPEN, label (L_OPEN)}, {STR_CFIRE, label (L_FIRE)}, {STR_CSTRAFE, label (L_STRAFE)},
        {STR_LEFT " ", label (L_LEFT)}, {STR_RIGHT " ", label (L_RIGHT)}, {STR_FRWD, label (L_FORWARD)}, {STR_BKWD, label (L_BACKWARD)},
        {STR_SIZE1, label (L_SIZE)}, {STR_SIZE2, label (L_ACCEPT)}, {STR_SIZE3, label (L_CANCEL)},
        {"Use " PAD_DPAD " to change the size", PAD_DPAD + label (L_SIZEPAD)}, {PAD_A " to accept", PAD_A + label (L_ACCEPTPAD)},
        {PAD_B " to cancel", PAD_B + label (L_CANCELPAD)},
        {QUITSUR, label (L_REALLYQUIT)}, {ENDGAMESTR, label (L_REALLYEND)}, {STR_LOADING "...", label (L_LOADING)},
        {CURGAME, label (L_CURRENT1) + "\n" + label (L_CURRENT2)},
        {GAMESVD, label (L_SAVED1) + "\n" + label (L_SAVED2) + "\n" + label (L_SAVED3)}
    };

    *count = lengthof(list);
    return list;
}

// The Japanese text for an English one, or the English one itself
const char *Pc98_Translate (const char *english)
{
    static std::string buffer;
    size_t count, length = strlen (english);
    const text_t *const list = texts (&count);
    const bool feed = length > 0 && english[length - 1] == '\n';

    if (feed)
        length--;
    for (size_t i = 0; i < count; i++)
        if (strlen (list[i].english) == length && !strncmp (list[i].english, english, length))
        {
            buffer = list[i].japanese + (feed ? "\n" : "");
            return buffer.c_str ();
        }
    return english;
}

static const picture_t &getpicture (int number)
{
    picture_t &picture = pictures[number - FIRSTPICTURE];

    if (picture.pixels == NULL)
    {
        const int size = picture.width * picture.height;
        const int start = offsets[number], length = offsets[number + 1] - start;

        picture.pixels = (byte *) calloc (1, size + 1);
        CHECKMALLOCRESULT(picture.pixels);
        if (length == size)
        {
            memcpy (picture.pixels, archive + start, size);     // not packed
            VL_MungePic (picture.pixels, picture.width, picture.height);
        }
        else if (length > 4)
            CAL_HuffExpand (archive + start + 4, length - 4, picture.pixels, size, tree);
    }
    return picture;
}

void Pc98_DrawPicture (int number, int left, int top)
{
    const picture_t &picture = getpicture (number);

    VL_MemToScreen (picture.pixels, picture.width, picture.height, left, top);
}

static byte getpixel (const picture_t &picture, int x, int y)
{
    const int quarter = picture.width >> 2;

    return x >= picture.width || y >= picture.height ? 0
        : picture.pixels[(x & 3) * quarter * picture.height + y * quarter + (x >> 2)];
}

int Pc98_LabelWidth (byte number)
{
    return number < L_FIRST || number >= L_LAST ? 0 : labels[number - L_FIRST].width + 1;
}

bool Pc98_LabelPixel (byte number, int x, int y)
{
    if (number < L_FIRST || number >= L_LAST)
        return false;

    const label_t &label = labels[number - L_FIRST];
    // The Q of the last line of the main menu goes below the base line
    const int row = y - (label.latin ? BASELINE - (label.height > 10 ? 9 : label.height) : BASELINE + 1 - label.height);

    if (x < 0 || x >= label.width || row < 0 || row >= label.height)
        return false;

    const picture_t &picture = getpicture (label.picture);

    // The text has a single color, at its right is the paper
    return getpixel (picture, label.left + x, label.top + row) != getpixel (picture, label.left + label.width + 1, label.top);
}

// lower = empty lines above the letters
fontstruct *MakeFont (const thinglyph_t *glyphs, int height, int lower)
{
    size_t size = sizeof(fontstruct);

    for (int i = 0; i < 95; i++)
        size += glyphs[i].width * height;

    byte *const data = (byte *) calloc (1, size);
    fontstruct *const font = (fontstruct *) data;
    int next = sizeof(fontstruct);

    CHECKMALLOCRESULT(data);
    font->height = (word) height;
    for (int i = 0; i < 95; i++)
    {
        const int width = glyphs[i].width;

        font->location[32 + i] = (word) next;
        font->width[32 + i] = (char) width;
        for (int j = 0; j < width * height; j++)
            data[next + j] = j / width < lower ? 0 : glyphs[i].rows[j / width - lower] >> (15 - j % width) & 1;
        next += width * height;
    }
    // The fonts of the PC have a second set of digits for the scores
    for (int i = 0; i < 10; i++)
    {
        font->location[129 + i] = font->location['0' + i];
        font->width[129 + i] = font->width['0' + i];
    }
    return font;
}

static void *loadfile (const char *name, size_t least, size_t *size)
{
    char *const path = DataFilePath (name, extension);
    void *data = NULL;
    struct stat info;

    if (stat (path, &info) || (size_t) info.st_size < least || !CA_LoadFile (path, &data))
        CA_CannotOpen (path);
    free (path);
    if (size)
        *size = (size_t) info.st_size;
    return data;
}

void Pc98_Setup (void)
{
    void *const head = loadfile ("98head.", sizeof(offsets), NULL);
    void *const dictionary = loadfile ("98dict.", 255 * sizeof(huffnode), NULL);

    memcpy (offsets, head, sizeof(offsets));
    memcpy (tree, dictionary, 255 * sizeof(huffnode));
    free (head);
    free (dictionary);
    archive = (byte *) loadfile ("98graph.", 4 + NUMPICTURES * 4, &archivesize);

    for (int i = 0; i < NUMPICTURES; i++)
    {
        const byte *const entry = archive + 4 + i * 4;

        if (offsets[i + FIRSTPICTURE] < 0 || offsets[i + FIRSTPICTURE + 1] < offsets[i + FIRSTPICTURE]
            || (size_t) offsets[i + FIRSTPICTURE + 1] > archivesize)
            Quit ("The file 98GRAPH.WL6 is damaged.");
        pictures[i].width = SDL_min (entry[0] | entry[1] << 8, 320);
        pictures[i].height = SDL_min (entry[2] | entry[3] << 8, 200);
    }

    pc98fonts[1] = MakeFont (thinbig, LINEHEIGHT);
    pc98fonts[2] = MakeFont (thinsmall, 10);
}
