// Wolfenstein 3D Classic Redux, Copyright (C) 2026 wierucha, GPL-2.0
//
// The music of the Macintosh version: notes in the MIDI format and sampled instruments. The 3DO version has
// the same songs on its disc, played by a band of its composer, and the player can choose them instead. They
// are read from the folder "Music" of the disc or from an image of the whole disc.

#include <math.h>
#include <map>
#include <algorithm>

#include "wl_def.h"
#include "port.h"
#include "burger.h"

const std::vector<byte> *Mac_Resource (const char *type, int number);
bool Mac_Sound (int number, bsound_t *out, int *loopstart, int *loopend);
extern SDL_Mutex *audioMutex;

typedef struct
{
    unsigned time;                          // in 1/60 of a second from the start
    byte status, first, second;
} event_t;

typedef struct
{
    bsound_t sound;
    int root, loopstart, loopend;
    bool loops, fixed, again;               // fixed = always with the same pitch, again = the same note starts over
} instrument_t;

typedef struct
{
    const instrument_t *instrument;         // NULL = free
    int channel, note;
    double position, step;
    float volume;
    int release;                            // how long a note still sounds after its end, -1 = it has not ended
} voice_t;

// This follows the sound driver of the game (SoundMusicSys by Steve Hales): it has 8 voices for the notes and
// counts in 1/60.15 of a second. All samples are played as if they had 22254 Hz, the numbers in them do not count.
// Notes and effects are mixed without any other volume, and the effects are twice as loud as a note.
#define VOICES     8
#define FEWVOICES  4                        // with so many of them, notes that have ended give their voice away first
#define RELEASE    20
#define DRIVERRATE 22254.5
#define TICKRATE   60.15
#define NOTELEVEL  32                       // of 128 for the whole range, see MixDigiChannels for the effects

static std::vector<event_t> events;
static std::map<int, instrument_t> instruments;
static voice_t voices[VOICES];
static int programs[16], volumes[16];
static size_t nextevent;
static unsigned songend, songtime;           // in 1/60 of a second
static double tickframes;                    // until the next one
static float tail;                           // a voice that was cut off fades out, there is no click
static int playing;                         // number of the song, 0 = none

// The song from the disc, and the last one while it fades out under the next. The original just cuts a song off, but
// most of the recordings begin so quietly that it would sound like the music was gone.
#define FADEFRAMES  44100

typedef struct
{
    std::vector<byte> data;
    size_t position;
    double fraction;
    int samples[2][2];                      // left and right, the last and the next one
} discsong_t;

static discsong_t disc, fading;
static int fadeframes;                      // left of the fade
static int fadingsong;
static bool usedisc;

/*
=============================================================================

                                THE DISC

=============================================================================
*/

static std::string discfolder, discimage;
static std::map<int, std::pair<Uint32, Uint32> > discfiles;     // block and size of each song in the image

static unsigned big32 (const byte *p) { return (unsigned) p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

// An image has the plain blocks of 2048 bytes or the whole sectors of the disc
static bool readblocks (SDL_IOStream *file, Uint32 block, Uint32 count, std::vector<byte> *out)
{
    byte head[16];

    if (SDL_SeekIO (file, 0, SDL_IO_SEEK_SET) < 0 || SDL_ReadIO (file, head, 16) != 16)
        return false;
    const bool raw = head[0] == 0 && head[1] == 0xff && head[10] == 0xff && head[11] == 0;
    const Sint64 stride = raw ? 2352 : 2048, offset = raw ? (head[15] == 2 ? 24 : 16) : 0;

    out->resize ((size_t) count * 2048);
    for (Uint32 i = 0; i < count; i++)
        if (SDL_SeekIO (file, (block + i) * stride + offset, SDL_IO_SEEK_SET) < 0
            || SDL_ReadIO (file, &(*out)[(size_t) i * 2048], 2048) != 2048)
            return false;
    return true;
}

static void searchfolder (SDL_IOStream *file, Uint32 block, int depth, bool music)
{
    std::vector<byte> data;

    for (int part = 0, count = 0; part >= 0 && count < 32 && readblocks (file, block + part, 1, &data); count++)
    {
        size_t position = big32 (&data[16]);
        const size_t end = SDL_min (big32 (&data[12]), 2048u);
        const int next = (int) big32 (&data[0]);

        while (position + 72 <= end)
        {
            const byte *const entry = &data[position];
            const std::string name ((const char *) entry + 32, strnlen ((const char *) entry + 32, 32));
            const Uint32 flags = big32 (entry), size = big32 (entry + 16), place = big32 (entry + 68);

            if ((flags & 255) == 7)
            {
                if (depth < 2)
                    searchfolder (file, place, depth + 1, name == "Music");
            }
            else if (music && !name.compare (0, 4, "Song"))
                discfiles[atoi (name.c_str () + 4)] = std::make_pair (place, size);
            position += 72 + 4 * big32 (entry + 64);
            if (flags & 0xc0000000)
                break;
        }
        part = next;
    }
}

static bool openimage (const std::string &path)
{
    SDL_IOStream *const file = SDL_IOFromFile (path.c_str (), "rb");
    std::vector<byte> data;

    discfiles.clear ();
    if (file == NULL)
        return false;
    // The volume header of the 3DO starts with 1 and five Z
    if (readblocks (file, 0, 1, &data) && data[0] == 1 && data[1] == 0x5a && data[5] == 0x5a)
        searchfolder (file, big32 (&data[100]), 0, false);
    SDL_CloseIO (file);
    return !discfiles.empty ();
}

bool MacMusic_IsDisc (const char *path)
{
    SDL_PathInfo info;

    return SDL_GetPathInfo (path, &info) && info.type == SDL_PATHTYPE_FILE && info.size > 50 << 20 && openimage (path);
}

// For the setup: takes the songs out of the image, the game reads them as single files too
bool MacMusic_CopySongs (const char *image, const char *folder)
{
    if (!MacMusic_IsDisc (image) || !SDL_CreateDirectory (folder))
        return false;

    SDL_IOStream *const file = SDL_IOFromFile (image, "rb");
    bool ok = file != NULL;
    for (std::map<int, std::pair<Uint32, Uint32> >::const_iterator i = discfiles.begin (); ok && i != discfiles.end (); ++i)
    {
        const std::string name = std::string (folder) + "/Song" + std::to_string (i->first);
        const Uint32 size = i->second.second;
        std::vector<byte> data;

        ok = size > 0 && size < 100u << 20 && readblocks (file, i->second.first, (size + 2047) / 2048, &data)
            && SDL_SaveFile (name.c_str (), &data[0], size);
    }
    if (!ok)
        for (std::map<int, std::pair<Uint32, Uint32> >::const_iterator i = discfiles.begin (); i != discfiles.end (); ++i)
            SDL_RemovePath ((std::string (folder) + "/Song" + std::to_string (i->first)).c_str ());
    if (file)
        SDL_CloseIO (file);
    return ok;
}

bool MacMusic_HaveCD (void)
{
    static int found = -1;

    if (found >= 0)
        return found != 0;
    found = 0;

    // The setup puts the game into a folder inside the one of the program, and the disc belongs next to the program.
    const char *const dirs[] = { datadir, SDL_GetBasePath () };
    for (size_t d = 0; d < lengthof(dirs) && !found; d++)
    {
        const char *const dir = dirs[d];
        if (dir == NULL)
            continue;

        int count = 0;
        char **const names = SDL_GlobDirectory (dir, NULL, 0, &count);
        for (int i = 0; names && i < count && !found; i++)
        {
            const std::string name = names[i], path = std::string (dir) + "/" + name;

            if (name.size () >= 7 && name.compare (name.size () - 7, 7, "Song133") == 0)
            {
                discfolder = path.substr (0, path.size () - 3);
                found = 1;
            }
            else if (name.size () > 4 && MacMusic_IsDisc (path.c_str ()))
            {
                discimage = path;
                found = 1;
            }
        }
        SDL_free (names);
    }
    return found != 0;
}

// The songs are AIFF-C files. A byte is the difference to the last sample or a whole one, both squared.
static bool loaddisc (int song)
{
    std::vector<byte> data;

    if (!discfolder.empty ())
    {
        size_t size = 0;
        void *const file = SDL_LoadFile ((discfolder + std::to_string (song)).c_str (), &size);

        if (file)
            data.assign ((byte *) file, (byte *) file + size);
        SDL_free (file);
    }
    else if (discfiles.count (song))
    {
        SDL_IOStream *const file = SDL_IOFromFile (discimage.c_str (), "rb");

        if (file)
        {
            if (!readblocks (file, discfiles[song].first, (discfiles[song].second + 2047) / 2048, &data))
                data.clear ();
            SDL_CloseIO (file);
            data.resize (SDL_min (data.size (), (size_t) discfiles[song].second));
        }
    }
    if (data.size () < 64 || memcmp (&data[0], "FORM", 4))
        return false;
    for (size_t position = 12; position + 8 <= data.size ();)
    {
        const size_t size = big32 (&data[position + 4]);

        if (!memcmp (&data[position], "SSND", 4))
        {
            const size_t start = SDL_min (position + 16, data.size ()), end = SDL_min (position + 8 + size, data.size ());

            disc.data.assign (data.begin () + start, data.begin () + end);
            return disc.data.size () > 1000;
        }
        position += 8 + size + (size & 1);
    }
    return false;
}

static void nextdiscframe (discsong_t *song)
{
    if (song->position + 2 > song->data.size ())
    {
        song->position = 0;
        song->samples[0][1] = song->samples[1][1] = 0;
    }
    for (int i = 0; i < 2; i++)
    {
        const int code = (signed char) song->data[song->position++], value = code * abs (code) * 2;

        song->samples[i][0] = song->samples[i][1];
        song->samples[i][1] = SDL_clamp ((code & 1 ? song->samples[i][1] : 0) + value, -32768, 32767);
    }
}

static void mixdisc (discsong_t *song, int *left, int *right)
{
    song->fraction += 44100.0 / param_samplerate;
    while (song->fraction >= 1)
    {
        nextdiscframe (song);
        song->fraction -= 1;
    }
    // Not louder than the notes
    *left = (int) (song->samples[0][0] + (song->samples[0][1] - song->samples[0][0]) * song->fraction) * 6 / 10;
    *right = (int) (song->samples[1][0] + (song->samples[1][1] - song->samples[1][0]) * song->fraction) * 6 / 10;
}

/*
=============================================================================

                                THE NOTES

=============================================================================
*/

static bool loadsong (int number)
{
    const std::vector<byte> *song = Mac_Resource ("SONG", number), *data;

    data = Mac_Resource ("Midi", song && song->size () >= 2 ? (*song)[0] << 8 | (*song)[1] : number);
    events.clear ();
    if (data == NULL || data->size () < 22 || memcmp (&(*data)[0], "MThd", 4))
        return false;

    const byte *const b = &(*data)[0];
    const size_t size = data->size ();
    const int division = b[12] << 8 | b[13];
    unsigned tempo = 500000;

    songend = 0;
    for (size_t track = 14; track + 8 <= size;)
    {
        size_t p = track + 8;
        const size_t end = SDL_min (p + big32 (b + track + 4), size);
        unsigned time = 0;
        byte status = 0;

        while (p < end)
        {
            unsigned delta = 0;
            while (p < end && (b[p] & 0x80))
                delta = delta << 7 | (b[p++] & 0x7f);
            if (p >= end)
                break;
            time += delta << 7 | b[p++];
            if (p < end && (b[p] & 0x80))
                status = b[p++];
            if (p >= end)
                break;

            if (status == 0xff || status >= 0xf0)
            {
                const byte type = status == 0xff ? b[p++] : 0;
                unsigned length = 0;

                while (p < end && (b[p] & 0x80))
                    length = length << 7 | (b[p++] & 0x7f);
                if (p >= end)
                    break;
                length = length << 7 | b[p++];
                if (type == 0x51 && p + 3 <= end)
                    tempo = b[p] << 16 | b[p + 1] << 8 | b[p + 2];
                p += length;
                status = 0;
                continue;
            }
            const bool two = (status & 0xe0) != 0xc0;
            const event_t event = { time, status, b[p], (byte) (two && p + 1 < end ? b[p + 1] : 0) };
            p += two ? 2 : 1;
            events.push_back (event);
        }
        songend = SDL_max (songend, time);
        track = end;
    }
    // The driver rounds the tempo to whole numbers of 1/60 of a second
    const unsigned beat = SDL_max (tempo / 16667, 1u), step = SDL_max (((unsigned) division << 6) / beat, 1u);
    for (size_t i = 0; i < events.size (); i++)
        events[i].time = (unsigned) (((Uint64) events[i].time << 6) / step);
    songend = (unsigned) (((Uint64) songend << 6) / step) + 1;
    std::stable_sort (events.begin (), events.end (), [](const event_t &a, const event_t &b) { return a.time < b.time; });
    return !events.empty () && songend > 0;
}

static const instrument_t *getinstrument (int number)
{
    const std::map<int, instrument_t>::iterator it = instruments.find (number);

    if (it != instruments.end ())
        return it->second.sound.samples.empty () ? NULL : &it->second;

    instrument_t &instrument = instruments[number];
    const std::vector<byte> *const data = Mac_Resource ("INST", number);

    if (data == NULL || data->size () < 12)
        return NULL;
    if (!Mac_Sound ((*data)[0] << 8 | (*data)[1], &instrument.sound, &instrument.loopstart, &instrument.loopend))
        return NULL;
    instrument.root = (*data)[3] ? (*data)[3] : 60;
    instrument.loops = !((*data)[5] & 0x20) && instrument.loopstart > 0 && instrument.loopend >= instrument.loopstart + 100;
    instrument.fixed = ((*data)[6] & 0x40) != 0;
    instrument.again = ((*data)[6] & 0x04) != 0;
    // The volume is worked into the samples, they have 8 bits before and after
    const int volume = (*data)[8] << 8 | (*data)[9], whole = SDL_max ((*data)[10] << 8 | (*data)[11], 1);
    if (volume && volume != whole)
        for (size_t i = 0; i < instrument.sound.samples.size (); i++)
            instrument.sound.samples[i] = (byte) (SDL_clamp ((instrument.sound.samples[i] - 128) * volume / whole, -128, 127) + 128);
    return &instrument;
}

static float voicesample (const voice_t &voice)
{
    const std::vector<byte> &samples = voice.instrument->sound.samples;
    const size_t position = (size_t) voice.position;

    if (position + 1 >= samples.size ())
        return 0;
    const float fraction = (float) (voice.position - position);
    return (samples[position] - 128 + (samples[position + 1] - samples[position]) * fraction) * voice.volume;
}

static void stopvoice (voice_t *voice)
{
    if (voice->instrument)
        tail += voicesample (*voice);
    voice->instrument = NULL;
}

// A note takes the voice of the same note, or a free one. NULL = there is none, then the note is left out.
static voice_t *findvoice (const instrument_t *instrument, int channel, int note)
{
    int busy = 0;

    for (int i = 0; i < VOICES; i++)
    {
        busy += voices[i].instrument != NULL;
        if (voices[i].instrument == instrument && voices[i].channel == channel && voices[i].note == note
            && (instrument->again || voices[i].release >= 0))
            return &voices[i];
    }
    if (busy >= FEWVOICES)
        for (int i = 0; i < VOICES; i++)
            if (voices[i].instrument && voices[i].release >= 0)
                return &voices[i];
    for (int i = 0; i < VOICES; i++)
        if (voices[i].instrument == NULL || voices[i].release >= 0)
            return &voices[i];
    return NULL;
}

static void doevent (const event_t &event, bool silent)
{
    const int channel = event.status & 15, type = event.status >> 4;

    if (type == 12)
        programs[channel] = event.first;
    else if (type == 11 && event.first == 7)
        volumes[channel] = event.second;
    else if (type == 8 || (type == 9 && event.second == 0))
    {
        for (int i = 0; i < VOICES; i++)
            if (voices[i].instrument && voices[i].channel == channel && voices[i].note == event.first)
                voices[i].release = RELEASE;
    }
    else if (type == 9 && !silent)
    {
        const instrument_t *const instrument = getinstrument (programs[channel]);
        const int volume = event.second * volumes[channel] / 127;
        voice_t *const voice = instrument && volume ? findvoice (instrument, channel, event.first) : NULL;

        if (voice == NULL)
            return;
        stopvoice (voice);
        voice->instrument = instrument;
        voice->channel = channel;
        voice->note = event.first;
        voice->position = 0;
        voice->step = DRIVERRATE / param_samplerate * (instrument->fixed ? 1 : pow (2.0, (event.first - instrument->root) / 12.0));
        voice->volume = volume >= 125 ? 1 : volume / 127.0f;
        voice->release = -1;
    }
}

static void nexttick (void)
{
    for (int i = 0; i < VOICES; i++)
        if (voices[i].instrument && voices[i].release >= 0 && voices[i].release-- == 0)
            stopvoice (&voices[i]);
    if (songtime >= songend)
    {
        songtime = 0;
        nextevent = 0;
    }
    while (nextevent < events.size () && events[nextevent].time <= songtime)
        doevent (events[nextevent++], false);
    songtime++;
}

// Adds the music to the stereo stream, the gain goes to 10000. The sound thread has the lock.
void MacMusic_Mix (Sint16 *out, int frames, int gain)
{
    if (SNESGAME)
        Snes_MixMusic (out, frames, gain);
    if (!playing && !fadeframes)
        return;

    for (int i = 0; i < frames; i++)
    {
        int left = 0, right = 0;

        if (playing && usedisc)
            mixdisc (&disc, &left, &right);
        else if (playing)
        {
            if (--tickframes <= 0)
            {
                tickframes += param_samplerate / TICKRATE;
                nexttick ();
            }

            float sum = tail;
            tail *= 0.99f;
            for (int j = 0; j < VOICES; j++)
            {
                voice_t &voice = voices[j];
                if (voice.instrument == NULL)
                    continue;

                const instrument_t &instrument = *voice.instrument;
                if (instrument.loops && voice.position >= instrument.loopend)
                    voice.position -= instrument.loopend - instrument.loopstart;
                if (voice.position + 1 >= instrument.sound.samples.size ())
                {
                    voice.instrument = NULL;
                    continue;
                }
                sum += voicesample (voice);
                voice.position += voice.step;
            }
            sum *= NOTELEVEL;
            left = right = (int) sum;
        }
        if (fadeframes)
        {
            int oldleft, oldright;

            mixdisc (&fading, &oldleft, &oldright);
            left += (int) (oldleft * (double) fadeframes / FADEFRAMES);
            right += (int) (oldright * (double) fadeframes / FADEFRAMES);
            fadeframes--;
        }
        out[2 * i] = (Sint16) SDL_clamp (out[2 * i] + left * (gain / 100) / 100, SDL_MIN_SINT16, SDL_MAX_SINT16);
        out[2 * i + 1] = (Sint16) SDL_clamp (out[2 * i + 1] + right * (gain / 100) / 100, SDL_MIN_SINT16, SDL_MAX_SINT16);
    }
}

// The position in seconds times ten
int MacMusic_Position (void)
{
    if (SNESGAME)
        return Snes_MusicPosition ();
    return !playing ? 0 : usedisc ? (int) (disc.position / 8820) : (int) (songtime / 6);
}

int MacMusic_Stop (void)
{
    if (SNESGAME)
        return Snes_StopMusic ();
    SDL_LockMutex (audioMutex);
    const int position = MacMusic_Position ();
    if (playing && usedisc)
    {
        fading.data.swap (disc.data);
        fading.position = disc.position;
        fading.fraction = disc.fraction;
        memcpy (fading.samples, disc.samples, sizeof(fading.samples));
        fadeframes = FADEFRAMES;
        fadingsong = playing;
    }
    playing = 0;
    memset (voices, 0, sizeof(voices));
    SDL_UnlockMutex (audioMutex);
    return position;
}

// Silence at once, for the pause
void MacMusic_NoFade (void)
{
    SDL_LockMutex (audioMutex);
    fadeframes = 0;
    SDL_UnlockMutex (audioMutex);
}

void MacMusic_Play (int song, int position)
{
    if (SNESGAME)
    {
        Snes_PlayMusic (song, position);
        return;
    }
    MacMusic_Stop ();
    if (song <= 0)
        return;
    if (song == fadingsong)
        MacMusic_NoFade ();                 // it would be there twice

    usedisc = port_cdmusic && MacMusic_HaveCD () && loaddisc (song);
    if (usedisc)
    {
        // Go on from here, the differences need a moment to find their way back
        disc.position = (size_t) position * 8820;
        if (position < 0 || disc.position + 4 > disc.data.size ())
            disc.position = 0;
        disc.fraction = 0;
        memset (disc.samples, 0, sizeof(disc.samples));
    }
    else
    {
        if (!loadsong (song))
            return;
        for (int i = 0; i < 16; i++)
        {
            programs[i] = 0;
            volumes[i] = 127;
        }
        nextevent = 0;
        songtime = SDL_max (position, 0) * 6 % songend;
        tickframes = 0;
        tail = 0;
        while (nextevent < events.size () && events[nextevent].time < songtime)
            doevent (events[nextevent++], true);
    }
    SDL_LockMutex (audioMutex);
    playing = song;
    SDL_UnlockMutex (audioMutex);
}
