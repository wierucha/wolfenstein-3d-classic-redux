// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Reads the files of the Macintosh version. A Macintosh file has a second part with numbered resources, and
// everything of the game is in there. Programs that copy such files keep this part in a file of its own
// (name.rsrc or ._name) or in a MacBinary file, all of them work here. The game is one file, and every
// episode is another one.

#include <map>
#include <algorithm>

#include "wl_def.h"
#include "burger.h"

typedef std::map<std::pair<unsigned, int>, std::vector<byte> > resources_t;

#define TYPE(a, b, c, d) ((unsigned) (a) << 24 | (b) << 16 | (c) << 8 | (d))
static const unsigned BRGR = TYPE ('B','R','G','R');

// Numbers of the resources
enum
{
    R_DARKER = 136, R_WALLLIST = 137, R_BJ = 141, R_HUD = 142, R_PALETTE = 145, R_MAPLIST = 146,
    R_SONGLIST = 147, R_MAPS = 200, R_WALLS = 300, R_SPRITES = 427
};

static resources_t game;
static std::vector<resources_t> episodes;
static std::string gamefile;
static std::vector<std::string> episodefiles;

static unsigned big16 (const byte *p) { return p[0] << 8 | p[1]; }
static unsigned big32 (const byte *p) { return (unsigned) p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

static std::vector<byte> readfile (const std::string &path)
{
    std::vector<byte> data;
    SDL_IOStream *const file = SDL_IOFromFile (path.c_str (), "rb");

    if (file == NULL)
        return data;
    const Sint64 size = SDL_GetIOSize (file);
    if (size >= 256 && size < 16 << 20)
    {
        data.resize ((size_t) size);
        if (SDL_ReadIO (file, &data[0], data.size ()) != data.size ())
            data.clear ();
    }
    SDL_CloseIO (file);
    return data;
}

// Takes the resources out of the second part of a file. With only set, only this type is read.
static bool parse (const byte *data, size_t size, resources_t *out)
{
    if (size < 256)
        return false;

    const size_t start = big32 (data), table = big32 (data + 4), length = big32 (data + 8), tablelength = big32 (data + 12);
    if (start < 16 || start > size || length > size - start || table > size || tablelength > size - table || tablelength < 30)
        return false;

    const byte *const map = data + table;
    const size_t types = big16 (map + 24);
    if (types + 2 > tablelength)
        return false;

    const int count = (int) (short) big16 (map + types) + 1;
    for (int i = 0; i < count; i++)
    {
        if (types + 10 + 8 * i > tablelength)
            return false;
        const byte *const entry = map + types + 2 + 8 * i;
        const unsigned type = big32 (entry);
        const int number = big16 (entry + 4) + 1;
        const size_t list = types + big16 (entry + 6);

        for (int j = 0; j < number; j++)
        {
            if (list + 12 * (j + 1) > tablelength)
                return false;
            const byte *const item = map + list + 12 * j;
            const size_t offset = big32 (item + 4) & 0xffffff;

            if (offset + 4 > length)
                return false;
            const byte *const content = data + start + offset;
            const size_t bytes = big32 (content);
            if (bytes > length - offset - 4)
                return false;
            (*out)[std::make_pair (type, (int) (short) big16 (item))].assign (content + 4, content + 4 + bytes);
        }
    }
    return !out->empty ();
}

static bool readresources (const std::string &path, resources_t *out)
{
    const std::vector<byte> data = readfile (path);

    out->clear ();
    if (data.size () < 256)
        return false;

    // AppleDouble and AppleSingle
    if (big32 (&data[0]) == 0x51607 || big32 (&data[0]) == 0x51600)
    {
        const unsigned entries = big16 (&data[24]);
        for (unsigned i = 0; i < entries && 26 + 12 * (i + 1) <= data.size (); i++)
        {
            const byte *const entry = &data[26 + 12 * i];
            const size_t offset = big32 (entry + 4), length = big32 (entry + 8);

            if (big32 (entry) == 2 && offset <= data.size () && length <= data.size () - offset)
                return parse (&data[offset], length, out);
        }
        return false;
    }

    // MacBinary: 128 bytes, then the first part, filled up to 128 again
    if (data[0] == 0 && data[1] > 0 && data[1] < 64 && data[74] == 0 && data[82] == 0)
    {
        const size_t first = big32 (&data[83]), second = big32 (&data[87]);
        const size_t offset = 128 + ((first + 127) & ~(size_t) 127);

        if (second && offset < data.size () && second <= data.size () - offset && parse (&data[offset], second, out))
            return true;
    }
    return parse (&data[0], data.size (), out);
}

static const std::vector<byte> *find (const resources_t &from, unsigned type, int number)
{
    const resources_t::const_iterator it = from.find (std::make_pair (type, number));

    return it == from.end () ? NULL : &it->second;
}

static void collect (const std::string &dir, int depth, std::vector<std::string> *files)
{
    int count = 0;
    char **const names = SDL_GlobDirectory (dir.c_str (), NULL, 0, &count);

    for (int i = 0; names && i < count; i++)
    {
        const std::string path = dir + "/" + names[i];
        SDL_PathInfo info;

        // The function goes into all folders by itself
        if (std::count (names[i], names[i] + strlen (names[i]), '/') + std::count (names[i], names[i] + strlen (names[i]), '\\') <= depth
            && SDL_GetPathInfo (path.c_str (), &info) && info.type == SDL_PATHTYPE_FILE && info.size > 2000 && info.size < 16 << 20)
            files->push_back (path);
    }
    SDL_free (names);
    std::sort (files->begin (), files->end ());
}

bool Mac_Find (const char *dir)
{
    std::vector<std::string> files;

    collect (dir, 2, &files);
    gamefile.clear ();
    episodefiles.clear ();
    for (size_t i = 0; i < files.size (); i++)
    {
        // The first bytes tell if it can be such a file
        byte head[16];
        SDL_IOStream *const file = SDL_IOFromFile (files[i].c_str (), "rb");
        const bool read = file && SDL_ReadIO (file, head, sizeof(head)) == sizeof(head);

        if (file)
            SDL_CloseIO (file);
        if (!read || head[0] != 0)
            continue;

        resources_t content;
        if (!readresources (files[i], &content))
            continue;
        if (find (content, BRGR, R_HUD) && find (content, BRGR, R_WALLS))
        {
            if (gamefile.empty ())
                gamefile = files[i];
            if (find (content, BRGR, R_MAPLIST) && find (content, BRGR, R_MAPS))
                episodefiles.push_back (files[i]);      // the first version has everything in one file
        }
        else if (find (content, BRGR, R_MAPLIST) && find (content, BRGR, R_MAPS))
            episodefiles.push_back (files[i]);
    }
    return !gamefile.empty () && !episodefiles.empty ();
}

std::vector<std::string> Mac_Files (void)
{
    std::vector<std::string> files (1, gamefile);

    for (size_t i = 0; i < episodefiles.size (); i++)
        if (episodefiles[i] != gamefile)
            files.push_back (episodefiles[i]);
    return files;
}

// Burger's packing: a bit for each byte, 0 = a word with the length and the way back
static std::vector<byte> unpack (const byte *in, size_t insize, size_t outsize, bool bigwords)
{
    std::vector<byte> out;
    size_t pos = 1;
    unsigned bits = insize ? in[0] | 0x100 : 0;

    out.reserve (outsize);
    while (out.size () < outsize && pos < insize)
    {
        if (bits & 1)
            out.push_back (in[pos++]);
        else
        {
            if (pos + 2 > insize)
                break;
            const unsigned word = bigwords ? big16 (in + pos) : in[pos] | in[pos + 1] << 8;
            const size_t back = 0x1000 - (word & 0xfff);

            pos += 2;
            for (unsigned i = 0; i < (word >> 12) + 3 && out.size () < outsize; i++)
                out.push_back (back <= out.size () ? out[out.size () - back] : 0);
        }
        bits >>= 1;
        if (bits == 1 && pos < insize)
            bits = in[pos++] | 0x100;
    }
    out.resize (outsize);
    return out;
}

static const std::vector<byte> &need (int number)
{
    const std::vector<byte> *const data = find (game, BRGR, number);

    if (data == NULL || data->size () < 8)
        Quit ("A part of the Macintosh game is missing (%d).", number);
    return *data;
}

// Pictures start with their size
static std::vector<byte> unpackpicture (const std::vector<byte> &data)
{
    return unpack (&data[4], data.size () - 4, SDL_min (big32 (&data[0]), 4u << 20), false);
}

static bpicture_t getshape (const std::vector<byte> &data, size_t offset, bool masked)
{
    bpicture_t picture;

    picture.width = picture.height = 0;
    if (offset + 4 > data.size ())
        return picture;

    const size_t width = big16 (&data[offset]), height = big16 (&data[offset + 2]), size = width * height;
    if (width > 1024 || height > 1024 || offset + 4 + size * (masked ? 2 : 1) > data.size ())
        return picture;
    picture.width = (int) width;
    picture.height = (int) height;
    picture.pixels.assign (data.begin () + offset + 4, data.begin () + offset + 4 + size);
    if (masked)
    {
        picture.mask.resize (size);
        for (size_t i = 0; i < size; i++)
            picture.mask[i] = data[offset + 4 + size + i] == 0;
    }
    return picture;
}

bpicture_t Mac_Picture (int number)
{
    const std::vector<byte> *const data = find (game, BRGR, number);

    if (data == NULL || data->size () < 8)
    {
        bpicture_t none;
        none.width = none.height = 0;
        return none;
    }
    // The three pictures of the player have a table in front
    const std::vector<byte> pixels = unpackpicture (*data);
    return getshape (pixels, 0, false);
}

// The pictures of the status bar and the weapons. There are sets for screens with 320, 512 and 640 columns.
bpicture_t Mac_HudShape (int set, int number, int *left, int *top)
{
    static std::vector<byte> sets[3];
    std::vector<byte> &data = sets[set];

    if (data.empty ())
        data = unpackpicture (need (R_HUD + set));
    if (left)
        *left = *top = 0;
    if (data.size () < (size_t) number * 4 + 4)
        return getshape (data, data.size (), false);

    size_t offset = big32 (&data[number * 4]);
    if (left == NULL)
    {
        // The faces, the keys and the digits lie on a flat box of one blue that shows on the marble of the bar
        const byte BOX = 6;
        bpicture_t shape = getshape (data, offset, false);

        if (number < 46)
            for (byte pixel : shape.pixels)
                shape.mask.push_back (pixel != BOX);
        return shape;
    }
    if (offset + 8 > data.size ())
        return getshape (data, data.size (), false);
    *left = big16 (&data[offset]);
    *top = big16 (&data[offset + 2]);
    return getshape (data, offset + 4, true);
}

bpicture_t Mac_Player (int number)
{
    const std::vector<byte> data = unpackpicture (need (R_BJ));

    return getshape (data, data.size () > 12 ? big32 (&data[number * 4]) : 0, false);
}

void Mac_Palette (int number, SDL_Color *palette)
{
    const std::vector<byte> &data = need (number);

    for (int i = 0; i < 256 && data.size () >= 768; i++)
    {
        palette[i].r = data[3 * i];
        palette[i].g = data[3 * i + 1];
        palette[i].b = data[3 * i + 2];
        palette[i].a = 255;
    }
}

static void loadwalls (void)
{
    const std::vector<byte> &list = need (R_WALLLIST), &darker = need (R_DARKER);

    for (int i = 0; i < 64 && 2 + 2 * i + 2 <= (int) list.size (); i++)
    {
        const unsigned number = big16 (&list[2 + 2 * i]);

        if (number == 0)
            continue;
        const std::vector<byte> *data = find (game, BRGR, number & 0x3fff);
        if (data == NULL)
            continue;
        bdata.walls[i] = unpack (&(*data)[0], data->size (), 128 * 128, false);
        if ((number & 0x8000) && darker.size () >= 256)
            for (size_t j = 0; j < bdata.walls[i].size (); j++)
                bdata.walls[i][j] = darker[bdata.walls[i][j]];
    }
}

static void loadsprite (int number)
{
    const std::vector<byte> *const packed = find (game, BRGR, R_SPRITES + number);
    bpicture_t &sprite = bdata.sprites[number];

    sprite.width = sprite.height = 0;
    if (packed == NULL || packed->size () < 4)
        return;

    const std::vector<byte> data = unpack (&(*packed)[2], packed->size () - 2, (*packed)[0] | (*packed)[1] << 8, false);
    if (data.size () < 4)
        return;

    const int width = SDL_min (big16 (&data[0]), 128u);
    sprite.width = width;
    sprite.height = 128;
    sprite.pixels.assign (width * 128, 0);
    sprite.mask.assign (width * 128, 0);
    for (int x = 0; x < width && 4 + 2 * (size_t) x <= data.size (); x++)
        // The runs of a column: first and last line times two, and where the pixels are
        for (size_t run = big16 (&data[2 + 2 * x]); run + 6 <= data.size () && big16 (&data[run]) != 0xffff; run += 6)
        {
            const int top = big16 (&data[run]) / 2, bottom = SDL_min (big16 (&data[run + 2]) / 2, 128u);

            for (int y = top; y < bottom; y++)
            {
                const size_t source = (big16 (&data[run + 4]) + y) & 0xffff;

                if (source < data.size ())
                {
                    sprite.pixels[y * width + x] = data[source];
                    sprite.mask[y * width + x] = 1;
                }
            }
        }
}

// Sampled sounds, "csnd" is a packed "snd " with the differences between the bytes
bool Mac_Sound (int number, bsound_t *out, int *loopstart, int *loopend)
{
    std::vector<byte> data;

    if (const std::vector<byte> *const plain = find (game, TYPE ('s','n','d',' '), number))
        data = *plain;
    else if (const std::vector<byte> *const packed = find (game, TYPE ('c','s','n','d'), number))
    {
        if (packed->size () < 8)
            return false;
        data = unpack (&(*packed)[4], packed->size () - 4, big32 (&(*packed)[0]) & 0xffffff, true);
        for (size_t i = 1; i < data.size (); i++)
            data[i] = (byte) (data[i] + data[i - 1]);
    }
    if (data.size () < 20)
        return false;

    // Format 1 has a list of synthesizers in front of the commands
    size_t pos = big16 (&data[0]) == 1 ? 4 + 6 * big16 (&data[2]) : 4;
    if (pos + 2 > data.size ())
        return false;
    const int commands = big16 (&data[pos]);
    for (int i = 0; i < commands && pos + 2 + 8 * (i + 1) <= data.size (); i++)
    {
        const byte *const command = &data[pos + 2 + 8 * i];
        const unsigned type = big16 (command);

        if (type != 0x8051 && type != 0x8050)
            continue;
        const size_t header = big32 (command + 4);
        if (header + 22 > data.size ())
            return false;
        const size_t length = SDL_min ((size_t) big32 (&data[header + 4]), data.size () - header - 22);

        out->rate = big32 (&data[header + 8]) >> 16;
        if (loopstart)
        {
            *loopstart = SDL_min (big32 (&data[header + 12]), (unsigned) length);
            *loopend = SDL_min (big32 (&data[header + 16]), (unsigned) length);
        }
        out->samples.assign (data.begin () + header + 22, data.begin () + header + 22 + length);
        return out->rate > 0;
    }
    return false;
}

const std::vector<byte> *Mac_Resource (const char *type, int number)
{
    return find (game, TYPE (type[0], type[1], type[2], type[3]), number);
}

// "2 Operation-Eisenfaust.rsrc" is "Operation: Eisenfaust"
static std::string episodename (const std::string &path)
{
    std::string name = path.substr (path.find_last_of ("/\\") + 1);
    static const char *const names[][2] =
    {
        { "Second", "The Second Encounter" }, { "Escape", "Escape from Wolfenstein" }, { "Eisenfaust", "Operation: Eisenfaust" },
        { "Die,", "Die, Fuhrer, Die!" }, { "Dark", "A Dark Secret" }, { "Trail", "Trail of the Madman" }, { "Confront", "Confrontation" }
    };

    for (size_t i = 0; i < lengthof(names); i++)
        if (name.find (names[i][0]) != std::string::npos)
            return names[i][1];

    if (name.compare (0, 2, "._") == 0)
        name.erase (0, 2);
    const size_t dot = name.rfind ('.');
    if (dot != std::string::npos && dot > 0)
        name.erase (dot);
    while (!name.empty () && (isdigit ((byte) name[0]) || name[0] == ' '))
        name.erase (0, 1);
    std::string plain;
    for (size_t i = 0; i < name.size (); i++)
        if ((byte) name[i] >= 32 && (byte) name[i] < 127)
            plain += name[i];
    return path == gamefile || plain.empty () ? "The First Encounter" : plain.substr (0, 28);
}

// A picture of the system with a palette of its own (QuickDraw, 256 colors, packed lines)
static bool readpict (const std::vector<byte> &data, bpicture_t *out, SDL_Color *palette)
{
    static const byte header[] = { 0x00, 0x11, 0x02, 0xff };
    size_t place = 10;

    if (data.size () < 60 || memcmp (&data[place], header, sizeof(header)))
        return false;
    place += 4 + 26;
    while (place + 80 < data.size () && big16 (&data[place]) != 0x98)
    {
        const unsigned opcode = big16 (&data[place]);

        if (opcode == 1)
            place += 2 + big16 (&data[place + 2]);          // the area that is visible
        else if (opcode == 0x1e || opcode == 0)
            place += 2;
        else if (opcode == 0xa0)
            place += 4;
        else if (opcode == 0xa1)
            place += 6 + ((big16 (&data[place + 4]) + 1) & ~1);
        else
            return false;
    }
    if (place + 80 >= data.size ())
        return false;

    const size_t pitch = big16 (&data[place + 2]) & 0x3fff;
    out->height = big16 (&data[place + 8]) - big16 (&data[place + 4]);
    out->width = big16 (&data[place + 10]) - big16 (&data[place + 6]);
    if (out->width <= 0 || out->height <= 0 || (size_t) out->width > pitch || out->width > 1024 || out->height > 1024
        || big16 (&data[place + 30]) != 8)
        return false;
    place += 48;

    const size_t colors = big16 (&data[place + 6]) + 1;
    place += 8;
    if (colors > 256 || place + 8 * colors + 18 > data.size ())
        return false;
    for (size_t i = 0; i < colors; i++, place += 8)
    {
        SDL_Color &color = palette[big16 (&data[place]) & 0x8000 ? i : big16 (&data[place]) & 255];

        color.r = data[place + 2];
        color.g = data[place + 4];
        color.b = data[place + 6];
        color.a = 255;
    }
    place += 18;

    out->pixels.assign (out->width * out->height, 0);
    out->mask.clear ();
    for (int y = 0; y < out->height; y++)
    {
        const size_t size = pitch > 250 ? 2 : 1;

        if (place + size > data.size ())
            return false;
        const size_t end = place + size + (size == 2 ? big16 (&data[place]) : data[place]);
        if (end > data.size ())
            return false;
        int x = 0;
        for (place += size; place < end;)
        {
            const int count = (signed char) data[place++];

            if (count >= 0)
                for (int i = 0; i <= count && place < end; i++, x++, place++)
                {
                    if (x < out->width)
                        out->pixels[y * out->width + x] = data[place];
                }
            else if (count > -128 && place < end)
            {
                for (int i = 0; i <= -count; i++, x++)
                    if (x < out->width)
                        out->pixels[y * out->width + x] = data[place];
                place++;
            }
        }
        place = end;
    }

    // The lines can be longer than what the picture shows
    const int shown = big16 (&data[8]) - big16 (&data[4]);
    if (shown > 0 && shown < out->width)
    {
        for (int y = 0; y < out->height; y++)
            memmove (&out->pixels[y * shown], &out->pixels[y * out->width], shown);
        out->width = shown;
        out->pixels.resize (out->width * out->height);
    }
    return true;
}

// The texts in a picture, they are drawn with the fonts of the system. The bold words are separate ones and have
// their place in a row of spaces.
static void readtexts (const std::vector<byte> &data, int left, int top, std::vector<mactext_t> *out)
{
    std::vector<mactext_t> lines;
    const bool words = data.size () > 11 && data[10] == 0;          // the newer kind has two bytes for every command
    size_t place = 10;
    int x = 0, y = 0;
    bool bold = false;

    while (place + 6 < data.size ())
    {
        int command, size = 0;

        if (words)
        {
            place += place & 1;
            command = big16 (&data[place]);
            place += 2;
        }
        else
            command = data[place++];
        const int first = place < data.size () ? data[place] : 0, second = place + 1 < data.size () ? data[place + 1] : 0;
        int text = -1;

        switch (command)
        {
            case 0x28: y = big16 (&data[place]); x = big16 (&data[place + 2]); text = 4; break;
            case 0x29: x += first; text = 1; break;
            case 0x2a: y += first; text = 1; break;
            case 0x2b: x += first; y += second; text = 2; break;
            case 0x04: bold = first & 1; size = 1; break;
            case 0x01: case 0x2c: case 0x2d: case 0x2e: size = (command == 1 ? 0 : 2) + big16 (&data[place]); break;
            case 0xa1: size = 4 + big16 (&data[place + 2]); break;
            case 0x03: case 0x05: case 0x08: case 0x0d: case 0x15: case 0x16: case 0x23: case 0xa0: size = 2; break;
            case 0x06: case 0x07: case 0x0b: case 0x0c: case 0x0e: case 0x0f: case 0x21: size = 4; break;
            case 0x1a: case 0x1b: case 0x1d: case 0x1f: case 0x22: size = 6; break;
            case 0x02: case 0x09: case 0x0a: case 0x10: case 0x20: case 0x30: case 0x31: size = 8; break;
            case 0x11: size = words ? 2 : 1; break;
            case 0xc00: size = 24; break;
            case 0x00: case 0x1c: case 0x1e: case 0x38: break;
            default: place = data.size (); continue;                // 0xff is the end
        }
        if (text >= 0)
        {
            const size_t start = place + text + 1;

            if (place + text >= data.size () || start + data[place + text] > data.size ())
                break;
            size = text + 1 + data[place + text];
            std::string line (data.begin () + start, data.begin () + place + size);
            for (size_t i = 0; i < line.size (); i++)
                if ((byte) line[i] < 32 || (byte) line[i] > 126)
                    line[i] = (byte) line[i] == 0xd5 ? '\'' : ' ';
            const mactext_t found = { x, y, bold, line };
            size_t i = 0;

            // A bold word goes into the gap that another line has for it, and the other way around
            for (; bold && i < lines.size (); i++)
            {
                const size_t from = lines[i].text.find ("          ");
                if (lines[i].y == y && from != std::string::npos)
                {
                    const size_t to = SDL_min (lines[i].text.find_first_not_of (' ', from), lines[i].text.size ());
                    lines[i].text.replace (from, to - from, (from ? " \1" : "\1") + line + "\1 ");
                    break;
                }
            }
            if (!bold || i == lines.size ())
                lines.push_back (found);
        }
        place += size;
    }
    for (size_t i = 0; i < lines.size (); i++)
    {
        lines[i].x += left;
        lines[i].y += top;
        out->push_back (lines[i]);
    }
}

// The window at the end of First Encounter: its icon and its texts with their places
bool Mac_Farewell (std::vector<mactext_t> *lines, bpicture_t *icon, SDL_Color *palette)
{
    const unsigned type = TYPE ('P','I','C','T');
    const std::vector<byte> *const main = find (game, type, 5010), *const corner = find (game, type, 5555),
                            *const small = find (game, TYPE ('c','i','c','n'), 4000);

    if (!main || main->size () < 12)
        return false;
    readtexts (*main, 64 - (short) big16 (&(*main)[4]), 12 - (short) big16 (&(*main)[2]), lines);
    if (corner && corner->size () > 12)
        readtexts (*corner, 307 - (short) big16 (&(*corner)[4]), 310 - (short) big16 (&(*corner)[2]), lines);

    // The icon has 32x32 pixels of 4 bits, after two masks and before that the list of its colors
    enum { MASK = 82, COLORS = MASK + 128 + 128 };
    if (small && small->size () > COLORS + 8)
    {
        const int count = big16 (&(*small)[COLORS + 6]) + 1;
        const size_t pixels = COLORS + 8 + 8 * count;

        if (count <= 16 && small->size () >= pixels + 512)
        {
            icon->width = icon->height = 32;
            icon->pixels.resize (1024);
            icon->mask.resize (1024);
            memset (palette, 0, 256 * sizeof(palette[0]));
            for (int i = 0; i < count; i++)
            {
                const byte *const entry = &(*small)[COLORS + 8 + 8 * i];
                palette[entry[1] & 15] = { entry[2], entry[4], entry[6], 255 };
            }
            for (int i = 0; i < 1024; i++)
            {
                icon->pixels[i] = (*small)[pixels + i / 2] >> (i & 1 ? 0 : 4) & 15;
                icon->mask[i] = (*small)[MASK + i / 8] >> (7 - (i & 7)) & 1;
            }
        }
    }
    return !lines->empty ();
}

// The faces of the window for the difficulty. The full game has them in one large picture.
bool Mac_Portrait (int number, bpicture_t *out, SDL_Color *palette)
{
    enum { WIDTH = 49, HEIGHT = 70 };
    static const struct { int x, y; } places[4] = { { 76, 66 }, { 231, 66 }, { 76, 168 }, { 231, 168 } };
    const unsigned type = TYPE ('P','I','C','T');
    const std::vector<byte> *const single = find (game, type, 128 + number), *const all = find (game, type, 128);
    bpicture_t picture;

    if (bdata.firstencounter)
        return single && readpict (*single, out, palette);
    if (!all || !readpict (*all, &picture, palette) || picture.width < places[number].x + WIDTH
        || picture.height < places[number].y + HEIGHT)
        return false;
    out->width = WIDTH;
    out->height = HEIGHT;
    out->mask.clear ();
    out->pixels.resize (WIDTH * HEIGHT);
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            out->pixels[y * WIDTH + x] = picture.pixels[(places[number].y + y) * picture.width + places[number].x + x];
    return true;
}

void Mac_Load (void)
{
    if (!readresources (gamefile, &game))
        Quit ("Could not read the Macintosh game.");

    bdata.texturesize = 128;
    bdata.spritesize = 128;
    bdata.ceiling = 0x2f;
    bdata.floor = 0x2a;
    bdata.firstencounter = find (game, BRGR, R_MAPLIST) != NULL;        // the other one has its levels in extra files

    for (size_t i = 0; i < episodefiles.size (); i++)
    {
        resources_t content;
        bepisode_t episode;

        if (!readresources (episodefiles[i], &content))
            continue;
        const std::vector<byte> &maps = *find (content, BRGR, R_MAPLIST);
        const std::vector<byte> *songs = find (content, BRGR, R_SONGLIST);
        if (songs == NULL)
            songs = find (game, BRGR, R_SONGLIST);

        const int count = SDL_min ((int) big16 (&maps[0]), BLEVELS);
        for (int j = 0; j < count && 14 + 10 * j <= (int) maps.size () && find (content, BRGR, R_MAPS + j); j++)
        {
            const byte *const entry = &maps[4 + 10 * j];
            const bmapinfo_t info = { (short) big16 (entry), (short) big16 (entry + 2), (int) big16 (entry + 4),
                                      (int) big16 (entry + 6), (int) big16 (entry + 8) };
            episode.maps.push_back (info);
        }
        for (size_t j = 0; songs && j + 2 <= songs->size (); j += 2)
            episode.songs.push_back (big16 (&(*songs)[j]));
        if (episode.maps.empty ())
            continue;
        episode.name = episodename (episodefiles[i]);
        // The big one is the game itself, the other ones are the episodes of the PC
        const bool first = episode.maps.size () > 10;
        bdata.episodes.insert (first ? bdata.episodes.begin () : bdata.episodes.end (), episode);
        episodes.insert (first ? episodes.begin () : episodes.end (), content);
    }
    if (bdata.episodes.empty ())
        Quit ("The levels of the Macintosh game are missing.");

    loadwalls ();
    for (int i = 1; i < NUMBSPRITES; i++)
        loadsprite (i);

    // The First Encounter does not have all of them, but the numbers are the same
    for (int i = 0; i <= BS_MECHSTEP; i++)
        Mac_Sound (128 + i, &bdata.sounds[i], NULL, NULL);
}

bool Mac_LoadMap (int episode, int map, bmap_t *out)
{
    const std::vector<byte> *const data = episode < (int) episodes.size () ? find (episodes[episode], BRGR, R_MAPS + map) : NULL;

    if (data == NULL || data->size () < 4168)
        return false;
    memcpy (out->tiles, &(*data)[0], sizeof(out->tiles));
    memcpy (out->soundareas, &(*data)[4096], sizeof(out->soundareas));

    // These four words are in the order of the Super Nintendo
    const int count = (*data)[4160] | (*data)[4161] << 8, start = (*data)[4162] | (*data)[4163] << 8;
    if (start > (int) data->size ())
        return false;
    out->spawns.assign (data->begin () + start, data->end ());
    out->numspawns = count;
    return true;
}
