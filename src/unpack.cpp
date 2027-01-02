// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// Takes the game out of old disk images and archives, so that nobody needs other programs for that:
//  - Macintosh: images of the floppy disks (HFS) with the installer, StuffIt archives (classic and version 5)
//  - PC-98: images of floppy disks and hard disks (FAT) with the installer or the installed game
// The files come from anywhere, so every offset in them is checked.
//
// The StuffIt methods 13 and 15 were written after the description in The Unarchiver by Dag Agren.

#include "wl_def.h"
#include "unpack.h"
#include "stuffit.h"

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <vector>

#define PC98EARLY 0

typedef std::vector<byte> bytes;

struct packedfile
{
    std::string name;               // with its folder
    std::shared_ptr<bytes> source;
    size_t offset, packed, size;
    int method;                     // -1 = the packing of the PC-98 installer
};
typedef std::vector<packedfile> packedfiles;

struct damaged { };                 // thrown if a file ends too early or makes no sense

// ---------------------------------------------------------------------------
// Reading

struct view
{
    const byte *data;
    size_t size;

    view (const bytes &from) : data (from.empty () ? NULL : &from[0]), size (from.size ()) { }
    view (const byte *from, size_t length) : data (from), size (length) { }

    void need (size_t at, size_t length) const { if (at > size || length > size - at) throw damaged (); }
    unsigned u8 (size_t at) const { need (at, 1); return data[at]; }
    unsigned b16 (size_t at) const { need (at, 2); return data[at] << 8 | data[at + 1]; }
    Uint32 b32 (size_t at) const { return (Uint32) b16 (at) << 16 | b16 (at + 2); }
    unsigned l16 (size_t at) const { need (at, 2); return data[at + 1] << 8 | data[at]; }
    Uint32 l32 (size_t at) const { return (Uint32) l16 (at + 2) << 16 | l16 (at); }
    bool is (size_t at, const char *text) const { return at <= size && strlen (text) <= size - at && !memcmp (data + at, text, strlen (text)); }
    view part (size_t at, size_t length) const { need (at, length); return view (data + at, length); }
};

struct bitreader
{
    view in;
    size_t pos;                     // in bits

    explicit bitreader (const view &from) : in (from), pos (0) { }
    int low (void)                  // lowest bit of each byte first
    {
        const int bit = in.u8 (pos / 8) >> (pos % 8) & 1;
        pos++;
        return bit;
    }
    int low (int count)
    {
        int value = 0;
        for (int i = 0; i < count; i++)
            value |= low () << i;
        return value;
    }
    int high (void)                 // highest bit first, zeros after the end
    {
        const int bit = pos / 8 < in.size ? in.data[pos / 8] >> (7 - pos % 8) & 1 : 0;
        if (pos++ / 8 > in.size + 16)
            throw damaged ();
        return bit;
    }
};

static bytes loadfile (const std::string &path)
{
    size_t size = 0;
    void *const data = SDL_LoadFile (path.c_str (), &size);
    bytes out;

    if (data != NULL)
        out.assign ((const byte *) data, (const byte *) data + size);
    SDL_free (data);
    return out;
}

// ---------------------------------------------------------------------------
// StuffIt, method 13: LZSS and Huffman codes with a window of 64K

struct codetree
{
    struct node { int next[2], value; };
    std::vector<node> nodes;

    codetree (void) { clear (); }
    void clear (void)
    {
        const node root = { { 0, 0 }, -1 };
        nodes.assign (1, root);
    }
    // The first bit is the highest one of the code
    void add (unsigned code, int length, int value)
    {
        int at = 0;

        for (int i = length - 1; i >= 0; i--)
        {
            const int bit = code >> i & 1;

            if (!nodes[at].next[bit])
            {
                const node empty = { { 0, 0 }, -1 };
                nodes[at].next[bit] = (int) nodes.size ();
                nodes.push_back (empty);
            }
            at = nodes[at].next[bit];
        }
        nodes[at].value = value;
    }
    template<class T> void build (const T *lengths, int count)
    {
        unsigned code = 0;

        clear ();
        for (int length = 1; length <= 32; length++, code <<= 1)
            for (int i = 0; i < count; i++)
                if (lengths[i] == length)
                    add (code++, length, i);
    }
    int read (bitreader *in) const
    {
        int at = 0;

        while (nodes[at].value < 0)
        {
            at = nodes[at].next[in->low ()];
            if (!at)
                throw damaged ();
        }
        return nodes[at].value;
    }
};

static void readcode (bitreader *in, const codetree &meta, int count, codetree *out)
{
    std::vector<int> lengths;
    int length = 0;

    while ((int) lengths.size () < count)
    {
        const int value = meta.read (in);
        int repeat = 1;

        if (value < 31)
            length = value + 1;
        else if (value == 31)
            length = -1;
        else if (value == 32)
            length++;
        else if (value == 33)
            length--;
        else if (value == 34)
            repeat = 1 + in->low ();
        else if (value == 35)
            repeat = 3 + in->low (3);
        else
            repeat = 11 + in->low (6);
        lengths.insert (lengths.end (), repeat, length);
    }
    out->build (&lengths[0], count);
}

static bytes unpack13 (const view &data, size_t size)
{
    codetree first, second, offsets;
    bitreader in (data);
    bytes out;
    const int head = in.low (8), kind = head >> 4;

    if (kind > 5)
        throw damaged ();
    if (kind)
    {
        first.build (firstlengths[kind - 1], 321);
        second.build (secondlengths[kind - 1], 321);
        offsets.build (offsetlengths[kind - 1], offsetsizes[kind - 1]);
    }
    else
    {
        codetree meta;

        for (int i = 0; i < 37; i++)
        {
            unsigned code = 0;                  // these are stored the other way round
            for (int bit = 0; bit < metalengths[i]; bit++)
                code = code << 1 | (metacodes[i] >> bit & 1);
            meta.add (code, metalengths[i], i);
        }
        readcode (&in, meta, 321, &first);
        if (head & 8)
            second = first;
        else
            readcode (&in, meta, 321, &second);
        readcode (&in, meta, (head & 7) + 10, &offsets);
    }

    const codetree *current = &first;
    out.reserve (size);
    while (out.size () < size)
    {
        const int value = current->read (&in);

        if (value < 0x100)
        {
            current = &first;
            out.push_back ((byte) value);
            continue;
        }
        if (value == 0x140)
            break;
        current = &second;

        const int length = value < 0x13e ? value - 0x100 + 3 : in.low (value == 0x13e ? 10 : 15) + 65;
        const int bits = offsets.read (&in);
        const size_t back = bits < 2 ? bits + 1 : (1 << (bits - 1)) + in.low (bits - 1) + 1;

        if (back > out.size ())
            throw damaged ();
        for (int i = 0; i < length && out.size () < size; i++)
            out.push_back (out[out.size () - back]);
    }
    return out;
}

// ---------------------------------------------------------------------------
// StuffIt, method 15: arithmetic coding and sorted blocks

struct arithmodel
{
    int first, count, step, limit, total, frequency[128];

    void set (int from, int to, int increment, int maximum)
    {
        first = from;
        count = to - from + 1;
        step = increment;
        limit = maximum;
        reset ();
    }
    void reset (void)
    {
        total = step * count;
        for (int i = 0; i < count; i++)
            frequency[i] = step;
    }
};

struct arithreader
{
    bitreader in;
    int range, code;

    explicit arithreader (const view &from) : in (from), range (1 << 25), code (0)
    {
        for (int i = 0; i < 26; i++)
            code = code << 1 | in.high ();
    }
    int symbol (arithmodel *model)
    {
        const int unit = range / model->total, wanted = code / unit;
        int low = 0, n = 0;

        while (n < model->count - 1 && low + model->frequency[n] <= wanted)
            low += model->frequency[n++];
        code -= unit * low;
        if (low + model->frequency[n] == model->total)
            range -= unit * low;
        else
            range = unit * model->frequency[n];
        if (range <= 0)
            throw damaged ();
        while (range <= 1 << 24)
        {
            range <<= 1;
            code = code << 1 | in.high ();
        }

        model->frequency[n] += model->step;
        model->total += model->step;
        if (model->total > model->limit)
        {
            model->total = 0;
            for (int i = 0; i < model->count; i++)
                model->total += model->frequency[i] = (model->frequency[i] + 1) >> 1;
        }
        return model->first + n;
    }
    Uint32 number (arithmodel *model, int bits)
    {
        Uint32 value = 0;
        for (int i = 0; i < bits; i++)
            value |= (Uint32) symbol (model) << i;
        return value;
    }
};

static bytes unpack15 (const view &data, size_t size)
{
    arithreader in (data);
    arithmodel plain, selector, groups[7];
    bytes out, block;
    std::vector<Uint32> order;

    plain.set (0, 1, 1, 256);
    selector.set (0, 10, 8, 1024);
    static const int steps[7] = { 8, 4, 4, 4, 2, 2, 1 };
    for (int i = 0; i < 7; i++)
        groups[i].set (2 << i, (4 << i) - 1, steps[i], 1024);

    if (in.number (&plain, 8) != 'A' || in.number (&plain, 8) != 's')
        throw damaged ();
    const int blockbits = in.number (&plain, 4) + 9;
    const size_t blocksize = (size_t) 1 << blockbits;
    bool finished = in.symbol (&plain) != 0;

    out.reserve (size);
    while (!finished && out.size () < size)
    {
        byte table[256];
        const bool random = in.symbol (&plain) != 0;
        Uint32 at = in.number (&plain, blockbits);

        for (int i = 0; i < 256; i++)
            table[i] = (byte) i;
        block.clear ();
        while (1)
        {
            int sel = in.symbol (&selector);

            if (sel < 2)
            {
                size_t zeros = 0, weight = 1;
                for (; sel < 2; weight *= 2, sel = in.symbol (&selector))
                {
                    zeros += weight << sel;
                    if (zeros > blocksize)
                        throw damaged ();
                }
                if (zeros > blocksize - block.size ())
                    throw damaged ();
                block.insert (block.end (), zeros, table[0]);
            }
            if (sel == 10)
                break;

            const int place = sel == 2 ? 1 : in.symbol (&groups[sel - 3]);
            const byte value = table[place];

            if (block.size () >= blocksize)
                throw damaged ();
            memmove (table + 1, table, place);
            table[0] = value;
            block.push_back (value);
        }
        if (at >= block.size ())
            throw damaged ();
        selector.reset ();
        for (int i = 0; i < 7; i++)
            groups[i].reset ();
        if (in.symbol (&plain))
        {
            in.number (&plain, 32);             // checksum
            finished = true;
        }

        // Back to the order before the sorting
        size_t starts[256] = { 0 }, sum = 0;
        for (size_t i = 0; i < block.size (); i++)
            starts[block[i]]++;
        for (int i = 0; i < 256; i++)
        {
            const size_t count = starts[i];
            starts[i] = sum;
            sum += count;
        }
        order.resize (block.size ());
        for (size_t i = 0; i < block.size (); i++)
            order[starts[block[i]]++] = (Uint32) i;

        // Four equal bytes are followed by the number of further ones
        int same = 0, last = 0, step = 0;
        size_t change = randomsteps[0];
        for (size_t i = 0; i < block.size () && out.size () < size; i++)
        {
            at = order[at];
            int value = block[at];

            if (random && change == i)
            {
                value ^= 1;
                step = (step + 1) & 255;
                change += randomsteps[step];
            }
            if (same == 4)
            {
                same = 0;
                out.insert (out.end (), SDL_min ((size_t) value, size - out.size ()), (byte) last);
                continue;
            }
            same = value == last ? same + 1 : 1;
            last = value;
            out.push_back ((byte) value);
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// The installer of the PC-98: LZW codes of 9 to 12 bits, then runs of equal bytes

static bytes unpackpc98 (const view &data, size_t size)
{
    std::vector<int> prefix (4096);
    std::vector<byte> suffix (4096);
    bytes codes, out, text;
    int width = 9, next = 258, previous = -1;
    size_t pos = 0;
    unsigned buffer = 0;
    int bits = 0;

    if (!data.is (0, "LZ"))
        return bytes (data.data, data.data + data.size);
    pos = 2;
    while (1)
    {
        while (bits < width && pos < data.size)
        {
            buffer |= data.data[pos++] << bits;
            bits += 8;
        }
        if (bits < width)
            break;
        const int code = buffer & ((1 << width) - 1);
        buffer >>= width;
        bits -= width;

        if (code == 257)
            break;
        if (code == 256)
        {
            width = 9;
            next = 258;
            previous = -1;
            continue;
        }
        if (code > next || (code == next && previous < 0) || (code > 255 && code < 258))
            throw damaged ();

        text.clear ();
        for (int c = code == next ? previous : code; ; c = prefix[c])
        {
            if (c < 256)
            {
                text.push_back ((byte) c);
                break;
            }
            text.push_back (suffix[c]);
        }
        const byte first = text.back ();
        codes.insert (codes.end (), text.rbegin (), text.rend ());
        if (code == next)
            codes.push_back (first);
        if (previous >= 0 && next < 4096)
        {
            prefix[next] = previous;
            suffix[next++] = first;
        }
        previous = code;
        if (next + PC98EARLY >= 1 << width && width < 12)
            width++;
    }

    for (size_t i = 0; i < codes.size () && out.size () < size; i++)
        if (codes[i] != 0x81)
            out.push_back (codes[i]);
        else if (++i < codes.size ())
        {
            if (!codes[i])
                out.push_back (0x81);
            else if (!out.empty ())
                out.insert (out.end (), codes[i] - 1, (byte) out.back ());
        }
    return out;
}

// ---------------------------------------------------------------------------

static bytes unpackfile (const packedfile &file)
{
    const view data = view (*file.source).part (file.offset, file.packed);

    switch (file.method)
    {
        case 0: return bytes (data.data, data.data + data.size);
        case 13: return unpack13 (data, file.size);
        case 15: return unpack15 (data, file.size);
        case -1: return unpackpc98 (data, file.size);
        default: throw damaged ();
    }
}

static std::string macname (const view &name)
{
    // The upper half of the characters of the Macintosh, without the signs that are no letters
    static const char *const upper[] = {
        "Ä", "Å", "Ç", "É", "Ñ", "Ö", "Ü", "á", "à", "â", "ä", "ã", "å", "ç", "é", "è",
        "ê", "ë", "í", "ì", "î", "ï", "ñ", "ó", "ò", "ô", "ö", "õ", "ú", "ù", "û", "ü" };
    std::string out;

    for (size_t i = 0; i < name.size; i++)
    {
        const byte c = name.data[i];

        if (c >= 0x80)
            out += c < 0xa0 ? upper[c - 0x80] : c == 0xa7 ? "ß" : "";
        else if (c >= 32 && !strchr ("\\/:*?\"<>|", c))
            out += (char) c;
    }
    while (!out.empty () && (out[out.size () - 1] == ' ' || out[out.size () - 1] == '.'))
        out.erase (out.size () - 1);
    return out.empty () ? "File" : out;
}

static void addfile (packedfiles *files, const std::string &name, const std::shared_ptr<bytes> &source, size_t offset, size_t packed,
                     size_t size, int method)
{
    const packedfile file = { name, source, offset, packed, size, method };

    if (size && size < 64 << 20)
        files->push_back (file);
}

static void readstuffit (const std::shared_ptr<bytes> &source, size_t start, packedfiles *files)
{
    const view in (*source);

    if (in.is (start, "StuffIt (c)1997-"))
    {
        std::map<Uint32, std::string> folders;
        int count = in.b16 (start + 92);
        size_t at = start + in.b32 (start + 94);

        for (int i = 0; i < count && count < 5000; i++)
        {
            if (in.b32 (at) != 0xa5a5a5a5)
                throw damaged ();
            const int version = in.u8 (at + 4), flags = in.u8 (at + 9);
            const size_t headersize = in.b16 (at + 6);
            const Uint32 folder = in.b32 (at + 26), size = in.b32 (at + 34), packed = in.b32 (at + 38);
            const size_t length = in.b16 (at + 30);
            size_t next = at + 48;

            if (flags & 0x40)
            {
                if (size == 0xffffffff)
                {
                    count++;
                    at += 48;
                    continue;
                }
            }
            else if (in.u8 (at + 47))
                throw damaged ();                       // with a password
            const std::string name = folders[folder] + macname (in.part (next, length));

            next += length;
            if (next < at + headersize)
                next += 4 + in.b16 (next);              // comment

            const bool resource = (in.b16 (next) & 1) != 0;
            next += 14 + (version == 1 ? 22 : 18);
            if (flags & 0x40)
            {
                folders[(Uint32) (at - start)] = name + "/";
                count += in.b16 (at + 46);
                at = next;
                continue;
            }
            size_t rsize = 0, rpacked = 0;
            int rmethod = 0;
            if (resource)
            {
                rsize = in.b32 (next);
                rpacked = in.b32 (next + 4);
                rmethod = in.u8 (next + 12);
                next += 14 + in.u8 (next + 13);
            }
            addfile (files, name + ".rsrc", source, next, rpacked, rsize, rmethod & 15);
            addfile (files, name, source, next + rpacked, packed, size, in.u8 (at + 46) & 15);
            at = next + rpacked + packed;
        }
        return;
    }

    std::vector<std::string> folders (1);
    const size_t end = SDL_min (in.size, start + in.b32 (start + 6));

    for (size_t at = start + 22; at + 112 <= end; )
    {
        const int rmethod = in.u8 (at), method = in.u8 (at + 1);
        const std::string name = folders.back () + macname (in.part (at + 3, SDL_min (in.u8 (at + 2), 31u)));

        if ((rmethod & ~0x90) == 0x20 || (method & ~0x90) == 0x20)
        {
            folders.push_back (name + "/");
            at += 112;
        }
        else if ((rmethod & ~0x90) == 0x21 || (method & ~0x90) == 0x21)
        {
            if (folders.size () > 1)
                folders.pop_back ();
            at += 112;
        }
        else
        {
            const size_t rpacked = in.b32 (at + 92), packed = in.b32 (at + 96);

            if ((rmethod | method) & 0x80)
                throw damaged ();
            addfile (files, name + ".rsrc", source, at + 112, rpacked, in.b32 (at + 84), rmethod & 15);
            addfile (files, name, source, at + 112 + rpacked, packed, in.b32 (at + 88), method & 15);
            at += 112 + rpacked + packed;
        }
    }
}

static bool isstuffit (const view &in, size_t at)
{
    return in.is (at, "StuffIt (c)1997-") || (in.is (at, "SIT!") && in.is (at + 10, "rLau"));
}

// ---------------------------------------------------------------------------
// Disks of the Macintosh

struct hfs
{
    const view in;
    size_t start, blocksize, firstblock;

    hfs (const std::shared_ptr<bytes> &from, size_t offset) : in (*from), start (offset)
    {
        blocksize = in.b32 (start + 1024 + 20);
        firstblock = in.b16 (start + 1024 + 28) * 512;
        if (!blocksize || blocksize % 512)
            throw damaged ();
    }

    // The three pieces in the list are enough for these disks
    bytes read (const view &extents, size_t size) const
    {
        bytes out;

        for (int i = 0; i < 3 && out.size () < size; i++)
        {
            const size_t from = start + firstblock + extents.b16 (4 * i) * blocksize;
            const view piece = in.part (from, SDL_min (extents.b16 (4 * i + 2) * blocksize, size - out.size ()));

            out.insert (out.end (), piece.data, piece.data + piece.size);
        }
        return out;
    }
};

typedef std::map<int, bytes> parts_t;       // of an archive that is spread over several disks

static void readhfs (const std::shared_ptr<bytes> &source, size_t start, packedfiles *files, std::map<std::string, parts_t> *archives)
{
    struct entry { std::string name; Uint32 parent; };
    const hfs disk (source, start);
    const size_t mdb = start + 1024;
    const bytes tree = disk.read (disk.in.part (mdb + 150, 12), disk.in.b32 (mdb + 146));
    const view catalog (tree);
    const size_t nodesize = catalog.b16 (14 + 18);
    std::map<Uint32, entry> folders;
    std::vector<size_t> found;
    size_t visited = 0;

    if (nodesize < 512)
        throw damaged ();
    for (Uint32 node = catalog.b32 (14 + 10); node; node = catalog.b32 (node * nodesize))
    {
        const size_t base = node * nodesize;
        const int records = catalog.b16 (base + 10);

        if (++visited > tree.size () / nodesize)
            throw damaged ();
        for (int i = 0; i < records; i++)
        {
            const size_t key = base + catalog.b16 (base + nodesize - 2 * (i + 1));
            const size_t data = key + ((catalog.u8 (key) + 2) & ~1);

            if (!catalog.u8 (key))
                continue;
            if (catalog.u8 (data) == 1)
            {
                const entry folder = { macname (catalog.part (key + 7, catalog.u8 (key + 6))), catalog.b32 (key + 2) };
                folders[catalog.b32 (data + 6)] = folder;
            }
            else if (catalog.u8 (data) == 2)
                found.push_back (key);
        }
    }

    for (size_t i = 0; i < found.size (); i++)
    {
        const size_t key = found[i], data = key + ((catalog.u8 (key) + 2) & ~1);
        std::string name = macname (catalog.part (key + 7, catalog.u8 (key + 6)));
        Uint32 parent = catalog.b32 (key + 2);

        for (int depth = 0; depth < 8 && parent > 2 && folders.count (parent); depth++, parent = folders[parent].parent)
            name = folders[parent].name + "/" + name;

        for (int fork = 0; fork < 2; fork++)
        {
            const size_t size = catalog.b32 (data + (fork ? 36 : 26));

            if (!size || size > 64 << 20)
                continue;
            const std::shared_ptr<bytes> content (new bytes (disk.read (catalog.part (data + (fork ? 86 : 74), 12), size)));
            if (content->size () < size)
                continue;

            // The installer has a head of 100 bytes before each part of its archive.
            const view file (*content);
            if (!fork && size > 200 && file.b16 (0) == 0x41a7 && file.u8 (4) < 64)
            {
                (*archives)[macname (file.part (5, file.u8 (4)))][file.b16 (2)] = bytes (content->begin () + 100, content->end ());
                continue;
            }
            if (!fork && isstuffit (file, 0))
            {
                readstuffit (content, 0, files);
                continue;
            }
            addfile (files, fork ? name + ".rsrc" : name, content, 0, size, size, 0);
        }
    }
}

// ---------------------------------------------------------------------------
// Disks of DOS

static void readfatfolder (const std::shared_ptr<bytes> &source, const std::string &folder, const std::vector<size_t> &sectors, size_t sectorsize,
                           size_t clustersize, size_t firstcluster, const std::vector<Uint32> &next, int depth, packedfiles *files)
{
    const view in (*source);

    for (size_t s = 0; s < sectors.size (); s++)
        for (size_t at = sectors[s]; at + 32 <= sectors[s] + sectorsize; at += 32)
        {
            const view entry = in.part (at, 32);
            std::string name;

            if (!entry.data[0])
                return;
            if (entry.data[0] == 0xe5 || entry.data[0] == '.' || entry.data[11] & 8)
                continue;
            for (int i = 0; i < 11; i++)
            {
                if (i == 8 && entry.data[8] != ' ')
                    name += '.';
                if (entry.data[i] > ' ' && entry.data[i] < 127 && !strchr ("\\/:*?\"<>|", entry.data[i]))
                    name += (char) entry.data[i];
            }

            const size_t size = entry.l32 (28);
            const bool isfolder = (entry.data[11] & 16) != 0;
            std::vector<size_t> clusters;

            for (Uint32 c = entry.l16 (26); c >= 2 && c < next.size () && clusters.size () <= next.size (); c = next[c])
                clusters.push_back (firstcluster + (c - 2) * clustersize);
            if (isfolder)
            {
                std::vector<size_t> inside;
                for (size_t i = 0; i < clusters.size (); i++)
                    for (size_t o = 0; o < clustersize; o += sectorsize)
                        inside.push_back (clusters[i] + o);
                if (depth < 4)
                    readfatfolder (source, folder + name + "/", inside, sectorsize, clustersize, firstcluster, next, depth + 1, files);
                continue;
            }
            if (size > clusters.size () * clustersize || size > 64 << 20)
                continue;
            std::shared_ptr<bytes> content (new bytes);
            for (size_t i = 0; i < clusters.size () && content->size () < size; i++)
            {
                const view piece = in.part (clusters[i], SDL_min (clustersize, size - content->size ()));
                content->insert (content->end (), piece.data, piece.data + piece.size);
            }
            addfile (files, folder + name, content, 0, size, size, 0);
        }
}

static bool readfat (const std::shared_ptr<bytes> &source, packedfiles *files)
{
    const view in (*source);

    // Some images have something else in front of the disk, and hard disks have several parts.
    for (size_t start = 0; start + 512 <= in.size && start < 4 << 20; start += 256)
    {
        const size_t sector = in.l16 (start + 11), cluster = in.data[start + 13] * sector, reserved = in.l16 (start + 14);
        const size_t copies = in.data[start + 16], rootsize = in.l16 (start + 17) * 32, fatsize = in.l16 (start + 22) * sector;
        size_t total = in.l16 (start + 19);

        if ((in.data[start] != 0xeb && in.data[start] != 0xe9) || (sector != 512 && sector != 1024 && sector != 2048) || !cluster
            || !reserved || reserved > 64 || !copies || copies > 2 || !rootsize || rootsize > 1 << 16 || !fatsize)
            continue;
        if (!total)
            total = in.l32 (start + 32);

        const size_t fat = start + reserved * sector, root = fat + copies * fatsize, firstcluster = root + rootsize;
        if (firstcluster >= in.size || total * sector < firstcluster - start)
            continue;

        const size_t clusters = SDL_min ((total * sector - (firstcluster - start)) / cluster, (size_t) 65520);
        std::vector<Uint32> next (clusters + 2);
        std::vector<size_t> rootsectors;

        for (size_t c = 0; c < next.size (); c++)
        {
            if (clusters >= 4085)
                next[c] = in.l16 (fat + c * 2);
            else
                next[c] = c & 1 ? in.l16 (fat + c * 3 / 2) >> 4 : in.l16 (fat + c * 3 / 2) & 0xfff;
        }
        for (size_t s = 0; s < rootsize; s += sector)
            rootsectors.push_back (root + s);
        readfatfolder (source, "", rootsectors, sector, cluster, firstcluster, next, 0, files);
        return true;
    }
    return false;
}

// Images that keep every sector with a head of its own (D88)
static bool joinsectors (const bytes &file, bytes *out)
{
    const view in (file);
    std::map<int, view> sectors;

    if (in.size < 0x2b0 || in.l32 (0x1c) > in.size || in.l32 (0x1c) < 0x2b0 || in.l32 (0x20) != 0x2b0)
        return false;
    for (int track = 0; track < 164; track++)
    {
        size_t at = in.l32 (0x20 + 4 * track);
        if (!at || at < 0x2b0)
            continue;
        for (int i = 0, count = in.l16 (at + 4); i < count; i++)
        {
            const size_t size = in.l16 (at + 14);
            sectors.insert (std::make_pair (in.data[at] << 16 | in.data[at + 1] << 8 | in.data[at + 2], in.part (at + 16, size)));
            at += 16 + size;
        }
    }
    for (std::map<int, view>::const_iterator it = sectors.begin (); it != sectors.end (); ++it)
        out->insert (out->end (), it->second.data, it->second.data + it->second.size);
    return !out->empty ();
}

// ---------------------------------------------------------------------------

static bool endswith (const std::string &name, const char *end)
{
    const size_t length = strlen (end);

    return name.size () >= length && !SDL_strcasecmp (name.c_str () + name.size () - length, end);
}

static std::string withoutfolder (const std::string &name)
{
    const size_t slash = name.rfind ('/');

    return slash == std::string::npos ? name : name.substr (slash + 1);
}

// The names of disk images and archives
bool Unpack_IsDisk (const char *name)
{
    static const char *const endings[] = { ".dsk", ".img", ".image", ".ima", ".dc42", ".hfv", ".toast", ".iso", ".sit", ".sea", ".bin", ".hdm", ".fdi",
                                           ".hdi", ".d88", ".88d", ".d98", ".tfd", ".xdf", ".dup", ".flp", ".vfd", ".nhd" };

    for (size_t i = 0; i < lengthof(endings); i++)
        if (endswith (name, endings[i]))
            return true;
    return false;
}

// All files in the disks and archives of a folder
static void readfolder (const char *dir, packedfiles *files)
{
    std::map<std::string, parts_t> archives;
    int count = 0;
    char **const names = SDL_GlobDirectory (dir, NULL, 0, &count);
    std::vector<std::string> paths;

    for (int i = 0; names && i < count; i++)
        if (!strpbrk (names[i], "/\\") && Unpack_IsDisk (names[i]))
            paths.push_back (std::string (dir) + "/" + names[i]);
    SDL_free (names);
    std::sort (paths.begin (), paths.end ());

    for (size_t i = 0; i < paths.size (); i++)
    {
        SDL_PathInfo info;

        if (!SDL_GetPathInfo (paths[i].c_str (), &info) || info.type != SDL_PATHTYPE_FILE || info.size < 100000 || info.size > 200 << 20)
            continue;
        const std::shared_ptr<bytes> source (new bytes (loadfile (paths[i])));
        const view in (*source);

        try
        {
            bytes joined;
            size_t disk = 0;

            if (isstuffit (in, 0) || isstuffit (in, 128))
                readstuffit (source, isstuffit (in, 0) ? 0 : 128, files);
            else if (in.is (1024, "BD") || (disk = 84, in.is (1024 + 84, "BD")))
                readhfs (source, disk, files, &archives);
            else if (in.is (512, "PM"))                 // with a list of partitions
            {
                for (Uint32 p = 0, partitions = in.b32 (512 + 4); p < partitions && p < 32; p++)
                    if (in.is (512 + 512 * p + 48, "Apple_HFS"))
                        readhfs (source, in.b32 (512 + 512 * p + 8) * (size_t) 512, files, &archives);
            }
            else if (joinsectors (*source, &joined))
                readfat (std::shared_ptr<bytes> (new bytes (joined)), files);
            else
                readfat (source, files);
        }
        catch (const damaged &)
        {
            printf ("%s cannot be read.\n", paths[i].c_str ());
        }
    }

    for (std::map<std::string, parts_t>::const_iterator it = archives.begin (); it != archives.end (); ++it)
    {
        const std::shared_ptr<bytes> whole (new bytes);

        for (parts_t::const_iterator part = it->second.begin (); part != it->second.end (); ++part)
            whole->insert (whole->end (), part->second.begin (), part->second.end ());
        try
        {
            if (isstuffit (*whole, 0))
                readstuffit (whole, 0, files);
        }
        catch (const damaged &)
        {
            printf ("A disk of %s is missing.\n", it->first.c_str ());
        }
    }

    // The installer of the PC-98 has a list of files in front and is spread over two disks.
    const std::shared_ptr<bytes> whole (new bytes);
    for (int part = 0; part < 9; part++)
        for (size_t i = 0; i < files->size (); i++)
            if (endswith (withoutfolder ((*files)[i].name), (std::string ("WOLF3D.00") + (char) ('0' + part)).c_str ()))
            {
                const bytes piece = unpackfile ((*files)[i]);
                whole->insert (whole->end (), piece.begin (), piece.end ());
                break;
            }
    try
    {
        const view in (*whole);
        const int number = whole->empty () ? 0 : in.u8 (0);
        packedfiles inside;
        size_t at = 2 + 16 * number;

        for (int i = 0; i < number; i++)
        {
            const size_t record = 2 + 16 * i, packed = in.l32 (record), size = in.l32 (record + 4), length = in.u8 (record + 15);
            const view name = in.part (at, length);

            in.need (at + length, packed);
            addfile (&inside, std::string ((const char *) name.data, strnlen ((const char *) name.data, length)), whole, at + length,
                     packed, size, packed == size ? 0 : -1);
            at += length + packed;
        }
        files->insert (files->end (), inside.begin (), inside.end ());
    }
    catch (const damaged &)
    {
    }
}

// Looks for disks and archives in a folder. Returns "mac", "mac1" (First Encounter) or "pc98" if there is a game in them, otherwise NULL.
// Its files are written into the target folder unless that is NULL.
const char *Unpack_Folder (const char *dir, const char *target)
{
    packedfiles files;
    const char *game = NULL;

    readfolder (dir, &files);
    for (size_t i = 0; i < files.size (); i++)
    {
        const std::string name = withoutfolder (files[i].name);

        if (!SDL_strncasecmp (name.c_str (), "Wolfenstein 3D", 14) && endswith (name, ".rsrc") && files[i].size > 1000000)
            game = "mac";
        else if (!SDL_strcasecmp (name.c_str (), "98GRAPH.WL6"))
            game = "pc98";
    }
    // The first release has only three floors.
    if (game != NULL && !strcmp (game, "mac"))
    {
        bool levels = false;

        for (size_t i = 0; i < files.size (); i++)
            levels |= files[i].name.find ("Levels/") != std::string::npos;
        if (!levels)
            game = "mac1";
    }
    if (game == NULL || target == NULL)
        return game;

    SDL_CreateDirectory (target);
    for (size_t i = 0; i < files.size (); i++)
    {
        const std::string name = withoutfolder (files[i].name);
        const bool level = files[i].name.find ("Levels/") != std::string::npos;
        std::string path = std::string (target) + "/";

        if (game[0] == 'm' ? !endswith (name, ".rsrc") || files[i].size < 2000 || !SDL_strcasecmp (name.c_str (), "Desktop.rsrc") || name.find ("Installer") != std::string::npos || !SDL_strncasecmp (name.c_str (), "Read", 4)
                           : !endswith (name, ".WL6") && SDL_strcasecmp (name.c_str (), "WOLF98.EXE"))
            continue;
        if (level)
        {
            path += "Levels/";
            SDL_CreateDirectory (path.c_str ());
        }
        try
        {
            const bytes data = unpackfile (files[i]);

            if (data.size () != files[i].size || !SDL_SaveFile ((path + name).c_str (), &data[0], data.size ()))
                return NULL;
        }
        catch (const damaged &)
        {
            printf ("%s is damaged.\n", name.c_str ());
            return NULL;
        }
    }
    return game;
}
