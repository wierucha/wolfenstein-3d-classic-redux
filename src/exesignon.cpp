// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// The startup screen is not in the data files, it is in the program of the original. Every release has
// another one, so it is taken from the WOLF3D.EXE next to the data. That file is packed with LZEXE 0.91,
// the ones of the prototypes are called WOLF1V.EXE, two of them are packed with PKLITE.

#include "wl_def.h"
#include "port.h"
#include <vector>

#define PICTURE (320 * 200)

// A part of the picture that is the same in all versions
#define ANCHOR      9695
#define ANCHORSIZE  57

typedef std::vector<byte> bytes;

static bool readfile (const char *path, bytes &data)
{
    FILE *const file = fopen (path, "rb");
    if (!file)
        return false;

    data.resize (1 << 20);
    data.resize (fread (data.data (), 1, data.size (), file));
    fclose (file);
    return true;
}

static size_t word16 (const bytes &data, size_t pos)
{
    return pos + 1 < data.size () ? data[pos] | data[pos + 1] << 8 : 0;
}

// Both packers mix single bits, 16 of them in a word, with whole bytes.
class bitreader
{
public:
    bitreader (const bytes &data, size_t start) : in (data), pos (start) { refill (); }

    int next () { return pos < in.size () ? in[pos++] : 0; }
    int bit ()
    {
        const int b = bits & 1;
        bits >>= 1;
        if (!--numbits)
            refill ();
        return b;
    }
    bool ended () const { return pos >= in.size (); }

private:
    void refill () { bits = next (); bits |= next () << 8; numbits = 16; }

    const bytes &in;
    size_t pos;
    unsigned bits;
    int numbits;
};

static bool copyback (bytes &out, int distance, int length)
{
    if (distance < 1 || (size_t) distance > out.size ())
        return false;
    while (length--)
        out.push_back (out[out.size () - distance]);
    return true;
}

static bytes unpklite (const bytes &in)
{
    // The lengths and distances have codes of three to seven bits.
    static const byte lengths[3][13] = {
        { 4, 0, 5, 6, 7, 0, 0, 0, 0, 0, 8, 9, 10 },
        { 0, 0, 11, 12, 25, 0, 0, 0, 0, 0, 13, 14, 15 },
        { 0, 0, 16, 17, 18, 0, 0, 0, 0, 0, 19, 20, 21 }
    };
    static const byte distances[] = { 1, 2, 0, 0, 3, 4, 5, 6, 0, 0, 0, 0, 0, 0, 0, 0, 7, 8, 9, 10, 11, 12, 13 };
    const size_t image = word16 (in, 8) * 16;
    size_t start = 0;
    bytes out;

    // mov cx,size; xor di,di; push di; mov si,address; cld; rep movsw; retf - the packed data is behind this part
    for (size_t i = image; i < image + 0x200 && i + 13 < in.size () && !start; i++)
        if (in[i] == 0xb9 && in[i + 3] == 0x33 && in[i + 4] == 0xff && in[i + 5] == 0x57 && in[i + 6] == 0xbe
            && in[i + 9] == 0xfc && in[i + 10] == 0xf3 && in[i + 11] == 0xa5 && in[i + 12] == 0xcb)
            start = image + ((word16 (in, i + 7) + 2 * word16 (in, i + 1) + 15) & ~15) - 0x100;
    if (!start)
        return out;

    bitreader r (in, start);
    while (!r.ended () && out.size () < 1 << 20)
    {
        if (!r.bit ())
        {
            out.push_back (r.next ());
            continue;
        }

        int length = r.bit () << 1;
        length |= r.bit ();
        if (length < 2)
        {
            int code = length << 1 | r.bit (), table = 0;
            bool done = code == 0;

            if (!done)
            {
                code = code << 1 | r.bit ();
                done = code < 5;
            }
            while (!done)
            {
                code = code << 1 | r.bit ();
                if (code <= 12 || table == 2)
                    break;
                table++;
                code = (code & 3) << 1 | r.bit ();
                done = code < 5;
            }
            length = code <= 12 ? lengths[table][code] : code + 9;
            if (length == 25)
            {
                const int more = r.next ();

                if (more == 0xff)
                    break;
                if (more == 0xfe)
                    continue;
                length += more;
            }
        }

        int high = 0;
        if (length != 2 && !r.bit ())
        {
            high = r.bit () << 2;
            high |= r.bit () << 1;
            high |= r.bit ();
            if (high >= 2)
                high = high << 1 | r.bit ();
            if (high >= 8)
                high = high << 1 | r.bit ();
            if (high >= 0x17)
                high = (high << 1 | r.bit ()) & 0x1f;
            else
                high = distances[high];
        }
        if (!copyback (out, high << 8 | r.next (), length))
            return bytes ();
    }
    return out;
}

// Returns the program without the relocations, or an empty one if it is damaged.
static bytes unpack (const bytes &in)
{
    bytes out;

    if (in.size () < 36 || memcmp (&in[0], "MZ", 2))
        return out;
    if (!memcmp (&in[30], "PKLITE", 6))
        return unpklite (in);
    if (memcmp (&in[28], "LZ91", 4))
        return in;                          // not packed, or in an unknown way

    const size_t paragraphs = word16 (in, 8) + word16 (in, 22);     // header and code segment
    bitreader r (in, (paragraphs - word16 (in, paragraphs * 16 + 8)) * 16);

    while (!r.ended () && out.size () < 1 << 20)
    {
        int length, distance;

        if (r.bit ())
        {
            out.push_back (r.next ());
            continue;
        }
        if (!r.bit ())
        {
            length = r.bit () << 1;
            length |= r.bit ();
            length += 2;
            distance = 0x100 - r.next ();
        }
        else
        {
            const int low = r.next (), high = r.next ();

            distance = 0x2000 - (low | (high & ~7) << 5);
            length = (high & 7) + 2;
            if (length == 2)
            {
                length = r.next ();
                if (length == 0)
                    break;
                if (length == 1)
                    continue;
                length++;
            }
        }
        if (!copyback (out, distance, length))
            return bytes ();
    }
    return out;
}

// Replaces the built-in picture with the one of this release, if the original program is there.
void LoadSignon (byte *picture)
{
    bytes file;
    char *const path = DataFilePath (PROTO ? "wolf1v." : gamelayout->spear ? "spear." : "wolf3d.", "exe");
    const bool found = readfile (path, file);

    free (path);
    if (!found)
        return;

    const bytes program = unpack (file);
    for (size_t i = ANCHOR; i + PICTURE - ANCHOR <= program.size (); i++)
    {
        if (memcmp (&program[i], picture + ANCHOR, ANCHORSIZE))
            continue;

        const byte *const candidate = &program[i - ANCHOR];
        int same = 0;
        for (int j = 0; j < PICTURE; j++)
            same += candidate[j] == picture[j];
        if (same > PICTURE / 2)
        {
            memcpy (picture, candidate, PICTURE);
            return;
        }
    }
}
