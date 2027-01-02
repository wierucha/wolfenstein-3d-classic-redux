// ID_CA.C

// this has been customized for WOLF

/*
=============================================================================

Id Software Caching Manager
---------------------------

Must be started BEFORE the memory manager, because it needs to get the headers
loaded into the data segment

=============================================================================
*/

#include <sys/types.h>
#include <sys/stat.h>
#if defined _WIN32
    #include <io.h>
#else
    #include <sys/uio.h>
    #include <unistd.h>
#endif

#include "wl_def.h"
#include "burger.h"


/*
=============================================================================

                             LOCAL CONSTANTS

=============================================================================
*/



typedef PACKED_STRUCT(
{
    word RLEWtag;
    int32_t headeroffsets[100];
}) mapfiletype;


/*
=============================================================================

                             GLOBAL VARIABLES

=============================================================================
*/

#define BUFFERSIZE 0x1000
static int32_t bufferseg[BUFFERSIZE/4];

int     mapon;

word    *mapsegs[MAPPLANES];
static maptype* mapheaderseg[NUMMAPS];
byte    *audiosegs[NUMSNDCHUNKS];
byte    *grsegs[NUMCHUNKS];

word    RLEWtag;

int     numEpisodesMissing = 0;

// Selected game version, must be set before CA_Startup().
const gamelayout_t *gamelayout;

/*
=============================================================================

                             LOCAL VARIABLES

=============================================================================
*/

char extension[5]; // Need a string, not constant to change cache files
char graphext[5];
char audioext[5];
static const char gheadname[] = "vgahead.";
static const char gfilename[] = "vgagraph.";
static const char gdictname[] = "vgadict.";
static const char mheadname[] = "maphead.";
static bool carmacized;                 // maps are in gamemaps.* (Carmack and RLEW) instead of maptemp.* (RLEW only)
static const char aheadname[] = "audiohed.";
static const char afilename[] = "audiot.";

void CA_CannotOpen(const char *string);
bool CA_LevelExists (int level);

#define MAXFILECHUNKS 640               // the early builds have hundreds of unused tiles
static int32_t  grstarts[MAXFILECHUNKS + 1];
static int32_t* audiostarts; // array of offsets in audio / audiot

huffnode grhuffman[255];

int    grhandle = -1;               // handle to EGAGRAPH
int    maphandle = -1;              // handle to MAPTEMP / GAMEMAPS
int    audiohandle = -1;            // handle to AUDIOT / AUDIO

int32_t   chunkcomplen,chunkexplen;

SDMode oldsoundmode;


static int32_t GRFILEPOS(const size_t idx)
{
	assert(idx < lengthof(grstarts));
	return grstarts[idx];
}

// Maps a logical graphics chunk to its position in VGAGRAPH, or -1 if this version lacks it.
static int physical_gr_chunk(const int chunk)
{
    return gamelayout->gfxmap[chunk];
}

// The other way round, for the picture numbers in the texts.
int CA_LogicalGrChunk(const int physical)
{
    for (int i = STARTPICS; i < NUMCHUNKS; i++)
        if (gamelayout->gfxmap[i] == physical)
            return i;
    return physical;
}

// Maps a logical audio chunk to its position in AUDIOT, or -1 if this version lacks it.
static int physical_audio_chunk(const int chunk)
{
    if (chunk < STARTMUSIC)
    {
        const int s = gamelayout->soundmap[chunk % LASTSOUND];
        return s == -1 ? -1 : chunk / LASTSOUND * gamelayout->lastsound + s;
    }

    const int m = gamelayout->musicmap[chunk - STARTMUSIC];
    return m == -1 ? -1 : 3 * gamelayout->lastsound + m;
}

/*
=============================================================================

                            LOW LEVEL ROUTINES

=============================================================================
*/

/*
============================
=
= CAL_GetGrChunkLength
=
= Gets the length of an explicit length chunk (not tiles)
= The file pointer is positioned so the compressed data can be read in next.
=
============================
*/

void CAL_GetGrChunkLength (int chunk)
{
    lseek(grhandle,GRFILEPOS(chunk),SEEK_SET);
    if (read(grhandle,&chunkexplen,sizeof(chunkexplen)) < 0)
    {
        return;
    }
    chunkcomplen = GRFILEPOS(chunk+1)-GRFILEPOS(chunk)-4;
}


/*
==========================
=
= CA_WriteFile
=
= Writes a file from a memory buffer
=
==========================
*/

boolean CA_WriteFile (const char *filename, void *ptr, int32_t length)
{
    const int handle = open(filename, O_CREAT | O_WRONLY | O_BINARY, 0644);
    if (handle == -1)
        return false;

    if (!write (handle,ptr,length))
    {
        close (handle);
        return false;
    }
    close (handle);
    return true;
}



/*
==========================
=
= CA_LoadFile
=
= Allocate space for and load a file
=
==========================
*/

boolean CA_LoadFile (const char *filename, memptr *ptr)
{
    int32_t size;

    const int handle = open(filename, O_RDONLY | O_BINARY);
    if (handle == -1)
        return false;

    size = lseek(handle, 0, SEEK_END);
    lseek(handle, 0, SEEK_SET);
    *ptr=malloc(size);
    CHECKMALLOCRESULT(*ptr);
    if (!read (handle,*ptr,size))
    {
        close (handle);
        return false;
    }
    close (handle);
    return true;
}

/*
============================================================================

                COMPRESSION routines, see JHUFF.C for more

============================================================================
*/

// The tiles of Spear of Destiny are fewer than their number says, what is missing becomes 0
void CAL_HuffExpand(const byte *source, int32_t sourcelength, byte *dest, int32_t length, huffnode *hufftable)
{
    const byte *const sourceend = source + sourcelength;
    byte *end;
    huffnode *headptr, *huffptr;

    if(!length || !dest)
    {
        Quit("length or dest is null!");
        return;
    }

    headptr = hufftable+254;        // head node is always node 254

    end=dest+length;

    byte val = 0;
    byte mask = 0;
    word nodeval;
    huffptr = headptr;
    while(1)
    {
        if(!mask)
        {
            if(source>=sourceend)
            {
                memset(dest, 0, end - dest);
                break;
            }
            val = *source++;
            mask = 1;
        }
        if(!(val & mask))
            nodeval = huffptr->bit0;
        else
            nodeval = huffptr->bit1;
        mask <<= 1;

        if(nodeval<256)
        {
            *dest++ = (byte) nodeval;
            huffptr = headptr;
            if(dest>=end) break;
        }
        else
        {
            huffptr = hufftable + (nodeval - 256);
        }
    }
}

/*
======================
=
= CAL_CarmackExpand
=
= Length is the length of the EXPANDED data
=
======================
*/

#define NEARTAG 0xa7
#define FARTAG  0xa8

void CAL_CarmackExpand (byte *source, word *dest, int length)
{
    word ch,chhigh,count,offset;
    byte *inptr;
    word *copyptr, *outptr;

    length/=2;

    inptr = (byte *) source;
    outptr = dest;

    while (length>0)
    {
        ch = READWORD(inptr);
        chhigh = ch>>8;
        if (chhigh == NEARTAG)
        {
            count = ch&0xff;
            if (!count)
            {                               // have to insert a word containing the tag byte
                ch |= *inptr++;
                *outptr++ = ch;
                length--;
            }
            else
            {
                offset = *inptr++;
                copyptr = outptr - offset;
                length -= count;
                if(length<0) return;
                while (count--)
                    *outptr++ = *copyptr++;
            }
        }
        else if (chhigh == FARTAG)
        {
            count = ch&0xff;
            if (!count)
            {                               // have to insert a word containing the tag byte
                ch |= *inptr++;
                *outptr++ = ch;
                length --;
            }
            else
            {
                offset = READWORD(inptr);
                copyptr = dest + offset;
                length -= count;
                if(length<0) return;
                while (count--)
                    *outptr++ = *copyptr++;
            }
        }
        else
        {
            *outptr++ = ch;
            length --;
        }
    }
}

/*
======================
=
= CA_RLEWcompress
=
======================
*/

int32_t CA_RLEWCompress (word *source, int32_t length, word *dest, word rlewtag)
{
    word value,count;
    unsigned i;
    word *start,*end;

    start = dest;

    end = source + (length+1)/2;

    //
    // compress it
    //
    do
    {
        count = 1;
        value = *source++;
        while (*source == value && source<end)
        {
            count++;
            source++;
        }
        if (count>3 || value == rlewtag)
        {
            //
            // send a tag / count / value string
            //
            *dest++ = rlewtag;
            *dest++ = count;
            *dest++ = value;
        }
        else
        {
            //
            // send word without compressing
            //
            for (i=1;i<=count;i++)
                *dest++ = value;
        }

    } while (source<end);

    return (int32_t)(2*(dest-start));
}


/*
======================
=
= CA_RLEWexpand
= length is EXPANDED length
=
======================
*/

void CA_RLEWexpand (word *source, word *dest, int32_t length, word rlewtag)
{
    word value,count,i;
    word *end=dest+length/2;

//
// expand it
//
    do
    {
        value = *source++;
        if (value != rlewtag)
            //
            // uncompressed
            //
            *dest++=value;
        else
        {
            //
            // compressed string
            //
            count = *source++;
            value = *source++;
            for (i=1;i<=count;i++)
                *dest++ = value;
        }
    } while (dest<end);
}



/*
=============================================================================

                                         CACHE MANAGER ROUTINES

=============================================================================
*/


/*
======================
=
= CAL_SetupGrFile
=
======================
*/

void CAL_SetupGrFile (void)
{
    char *fname;
    int handle;
    byte *compseg;


//
// load ???dict.ext (huffman dictionary for graphics files)
//

    fname = DataFilePath(gdictname, graphext);

    handle = open(fname, O_RDONLY | O_BINARY);
    if (handle == -1)
        CA_CannotOpen(fname);
    free(fname);

    if (read(handle, grhuffman, sizeof(grhuffman)) < 0)
    {
        close(handle);
        return;
    }
    close(handle);

    // load the data offsets from ???head.ext
    fname = DataFilePath(gheadname, graphext);

    handle = open(fname, O_RDONLY | O_BINARY);
    if (handle == -1)
        CA_CannotOpen(fname);

    long headersize = lseek(handle, 0, SEEK_END);
    lseek(handle, 0, SEEK_SET);

    const int numoffsets = gamelayout->numchunks + 1;
    const int expectedsize = numoffsets - numEpisodesMissing;

    if(!param_ignorenumchunks && headersize / 3 != (long) expectedsize)
        Quit("%s does not match the detected game version (%s):\n"
            "it contains %i offsets instead of %i!\n\n"
            "(For mod developers: perhaps you forgot to update the layout tables?)",
            fname, gamelayout->name, headersize / 3, expectedsize);
    free(fname);

    byte data[(MAXFILECHUNKS + 1) * 3];
    if (read(handle, data, numoffsets * 3) < 0)
    {
        close(handle);
        return;
    }
    close(handle);

    const byte* d = data;
    for (int32_t* i = grstarts; i != grstarts + numoffsets; ++i)
    {
        const int32_t val = d[0] | d[1] << 8 | d[2] << 16;
        *i = (val == 0x00FFFFFF ? -1 : val);
        d += 3;
    }

//
// Open the graphics file, leaving it open until the game is finished
//
    fname = DataFilePath(gfilename, graphext);

    grhandle = open(fname, O_RDONLY | O_BINARY);
    if (grhandle == -1)
        CA_CannotOpen(fname);
    free(fname);


//
// load the pic and sprite headers into the arrays in the data segment
//
    // The table in the file is in physical order, pictable is indexed by logical chunk.
    const int numpics = gamelayout->gfxmap[TILE8] - STARTPICS;
    pictabletype *const filetable = (pictabletype *) malloc(numpics*sizeof(pictabletype));
    CHECKMALLOCRESULT(filetable);
    pictable=(pictabletype *) calloc(NUMPICS, sizeof(pictabletype));
    CHECKMALLOCRESULT(pictable);
    CAL_GetGrChunkLength(STRUCTPIC);                // position file pointer
    compseg=(byte *) malloc(chunkcomplen);
    CHECKMALLOCRESULT(compseg);
    if (read (grhandle,compseg,chunkcomplen) < 0)
    {
        free(compseg);
        free(filetable);
        return;
    }
    CAL_HuffExpand(compseg, chunkcomplen, (byte*)filetable, numpics * sizeof(pictabletype), grhuffman);
    free(compseg);

    for (int i = STARTPICS; i < TILE8; i++)
    {
        const int physical = gamelayout->gfxmap[i];
        if (physical != -1)
            pictable[i - STARTPICS] = filetable[physical - STARTPICS];
    }
    free(filetable);
}

//==========================================================================


/*
======================
=
= CAL_SetupMapFile
=
======================
*/

void CAL_SetupMapFile (void)
{
    int     i;
    int handle;
    int32_t length,pos;
    char *fname;

//
// load maphead.ext (offsets and tileinfo for map file)
//
    fname = DataFilePath(mheadname, extension);

    handle = open(fname, O_RDONLY | O_BINARY);
    if (handle == -1)
        CA_CannotOpen(fname);
    free(fname);

    length = NUMMAPS*4+2; // used to be "filelength(handle);"
    mapfiletype *tinf=(mapfiletype *) malloc(sizeof(mapfiletype));
    CHECKMALLOCRESULT(tinf);
    memset(tinf, 0xff, sizeof(mapfiletype));     // a short file has no more maps
    if (read(handle, tinf, length) < 0)
    {
        close(handle);
        free(tinf);
        return;
    }
    close(handle);

    RLEWtag=tinf->RLEWtag;

//
// open the data file
//
    fname = DataFilePath("gamemaps.", extension);

    maphandle = open(fname, O_RDONLY | O_BINARY);

    // The sets from the developers have both files, but the offsets fit only one of them.
    if (maphandle != -1)
    {
        maptype first;

        memset (&first, 0, sizeof(first));
        lseek (maphandle, tinf->headeroffsets[0], SEEK_SET);
        if (read (maphandle, &first, sizeof(first)) < (int) sizeof(first)
            || first.width != MAPSIZE || first.height != MAPSIZE)
        {
            char *const tempname = DataFilePath("maptemp.", extension);
            const int temp = open(tempname, O_RDONLY | O_BINARY);

            free (tempname);
            if (temp != -1)
            {
                close (temp);
                close (maphandle);
                maphandle = -1;
            }
        }
    }
    carmacized = maphandle != -1;

    if (!carmacized)
    {
        char *const tempname = DataFilePath("maptemp.", extension);

        maphandle = open(tempname, O_RDONLY | O_BINARY);
        free(tempname);
        if (maphandle == -1)
            CA_CannotOpen(fname);
    }
    free(fname);

//
// load all map header
//
    for (i=0;i<NUMMAPS;i++)
    {
        pos = tinf->headeroffsets[i];
        if (pos<0)                          // $FFFFFFFF start is a sparse map
            continue;

        mapheaderseg[i]=(maptype *) malloc(sizeof(maptype));
        CHECKMALLOCRESULT(mapheaderseg[i]);
        lseek(maphandle,pos,SEEK_SET);
        if (read (maphandle,(memptr)mapheaderseg[i],sizeof(maptype)) < 0)
        {
            free(tinf);
            return;
        }
    }

    free(tinf);

//
// allocate space for 3 64*64 planes
//
    for (i=0;i<MAPPLANES;i++)
    {
        mapsegs[i]=(word *) malloc(maparea*2);
        CHECKMALLOCRESULT(mapsegs[i]);
    }
}


//==========================================================================


/*
======================
=
= CAL_SetupAudioFile
=
======================
*/

void CAL_SetupAudioFile (void)
{
    char *fname;

//
// load audiohed.ext (offsets for audio file)
//
    fname = DataFilePath(aheadname, audioext);

    void* ptr;
    if (!CA_LoadFile(fname, &ptr))
        CA_CannotOpen(fname);
    free(fname);
    audiostarts = (int32_t*)ptr;

//
// open the data file
//
    fname = DataFilePath(afilename, audioext);

    audiohandle = open(fname, O_RDONLY | O_BINARY);
    if (audiohandle == -1)
        CA_CannotOpen(fname);
    free(fname);
}

//==========================================================================


/*
======================
=
= CA_Startup
=
= Open all files and load in headers
=
======================
*/

void CA_Startup (void)
{
    if (BURGER)
    {
        pictable = (pictabletype *) calloc(NUMPICS, sizeof(pictabletype));
        CHECKMALLOCRESULT(pictable);
        for (int i = 0; i < MAPPLANES; i++)
        {
            mapsegs[i] = (word *) malloc(maparea * 2);
            CHECKMALLOCRESULT(mapsegs[i]);
        }
        mapon = -1;
        return;
    }


    assert(gamelayout != NULL);

    CAL_SetupMapFile ();
    CAL_SetupGrFile ();
    CAL_SetupAudioFile ();

    mapon = -1;
}

//==========================================================================


/*
======================
=
= CA_Shutdown
=
= Closes all files
=
======================
*/

void CA_Shutdown (void)
{
    int i,start = STARTPCSOUNDS;

    if(maphandle != -1)
        close(maphandle);
    if(grhandle != -1)
        close(grhandle);
    if(audiohandle != -1)
        close(audiohandle);

    for(i=0; i<NUMCHUNKS; i++)
        UNCACHEGRCHUNK(i);
    free(pictable);

    switch(oldsoundmode)
    {
        case sdm_Off:
            return;
        case sdm_PC:
            start = STARTPCSOUNDS;
            break;
        case sdm_AdLib:
            start = STARTADLIBSOUNDS;
            break;
    }

    for(i=0; i<NUMSOUNDS; i++,start++)
        UNCACHEAUDIOCHUNK(start);
}

//===========================================================================

/*
======================
=
= CA_CacheAudioChunk
=
======================
*/

int32_t CA_CacheAudioChunk (int chunk)
{
    const int physical = physical_audio_chunk(chunk);
    if (physical == -1)
        return 0;                           // not in this version

    const int32_t pos = audiostarts[physical];
    const int32_t size = audiostarts[physical+1]-pos;

    if (audiosegs[chunk])
        return size;                        // already in memory

    audiosegs[chunk]=(byte *) malloc(size);
    CHECKMALLOCRESULT(audiosegs[chunk]);

    lseek(audiohandle,pos,SEEK_SET);
    if (read(audiohandle,audiosegs[chunk],size) < 0)
    {
        free(audiosegs[chunk]);
        audiosegs[chunk] = NULL;
        return 0;
    }

    return size;
}

void CA_CacheAdlibSoundChunk (int chunk)
{
    const int physical = physical_audio_chunk(chunk);
    if (physical == -1)
        return;                            // not in this version

    const int32_t pos = audiostarts[physical];
    const int32_t size = audiostarts[physical+1]-pos;

    if (audiosegs[chunk])
        return;                        // already in memory

    lseek(audiohandle, pos, SEEK_SET);
    if (read(audiohandle, bufferseg, ORIG_ADLIBSOUND_SIZE - 1) < 0) // without data[1]
    {
        return;
    }

    audiosegs[chunk] = (byte *) malloc(size + sizeof(AdLibSound) - ORIG_ADLIBSOUND_SIZE);
    CHECKMALLOCRESULT(audiosegs[chunk]);
    void *p = audiosegs[chunk];
    AdLibSound *sound = (AdLibSound *) p;

    byte *ptr = (byte *) bufferseg;
    sound->common.length = READLONGWORD(ptr);
    sound->common.priority = READWORD(ptr);
    sound->inst.mChar = *ptr++;
    sound->inst.cChar = *ptr++;
    sound->inst.mScale = *ptr++;
    sound->inst.cScale = *ptr++;
    sound->inst.mAttack = *ptr++;
    sound->inst.cAttack = *ptr++;
    sound->inst.mSus = *ptr++;
    sound->inst.cSus = *ptr++;
    sound->inst.mWave = *ptr++;
    sound->inst.cWave = *ptr++;
    sound->inst.nConn = *ptr++;
    sound->inst.voice = *ptr++;
    sound->inst.mode = *ptr++;
    sound->inst.unused[0] = *ptr++;
    sound->inst.unused[1] = *ptr++;
    sound->inst.unused[2] = *ptr++;
    sound->block = *ptr++;

    if (read(audiohandle, sound->data, size - ORIG_ADLIBSOUND_SIZE + 1) < 0) // + 1 because of byte data[1]
    {
        free(audiosegs[chunk]);
        audiosegs[chunk] = NULL;
        return;
    }

    audiosegs[chunk]=(byte *) sound;
}

//===========================================================================

/*
======================
=
= CA_LoadAllSounds
=
= Purges all sounds, then loads all new ones (mode switch)
=
======================
*/

void CA_LoadAllSounds (void)
{
    unsigned start = STARTPCSOUNDS,i;

    // Already loaded ones stay, one of them may still be playing
    if (oldsoundmode == SoundMode)
        goto cachein;

    switch (oldsoundmode)
    {
        case sdm_Off:
            goto cachein;
        case sdm_PC:
            start = STARTPCSOUNDS;
            break;
        case sdm_AdLib:
            start = STARTADLIBSOUNDS;
            break;
    }

    for (i=0;i<NUMSOUNDS;i++,start++)
        UNCACHEAUDIOCHUNK(start);

cachein:

    oldsoundmode = SoundMode;

    switch (SoundMode)
    {
        case sdm_Off:
            start = STARTADLIBSOUNDS;   // needed for priorities...
            break;
        case sdm_PC:
            start = STARTPCSOUNDS;
            break;
        case sdm_AdLib:
            start = STARTADLIBSOUNDS;
            break;
    }

    if(start == STARTADLIBSOUNDS)
    {
        for (i=0;i<NUMSOUNDS;i++,start++)
            CA_CacheAdlibSoundChunk(start);
    }
    else
    {
        for (i=0;i<NUMSOUNDS;i++,start++)
            CA_CacheAudioChunk(start);
    }
}

//===========================================================================


/*
======================
=
= CAL_ExpandGrChunk
=
= Does whatever is needed with a pointer to a compressed chunk
=
======================
*/

static void CAL_ExpandGrChunk (int chunk, int32_t *source, int32_t compressed)
{
    int32_t    expanded;

    if (chunk >= STARTTILE8 && chunk < STARTEXTERNS)
    {
        //
        // expanded sizes of tile8/16/32 are implicit
        //

#define BLOCK           64
#define MASKBLOCK       128

        if (chunk<STARTTILE8M)          // tile 8s are all in one chunk!
            expanded = BLOCK*NUMTILE8;
        else if (chunk<STARTTILE16)
            expanded = MASKBLOCK*NUMTILE8M;
        else if (chunk<STARTTILE16M)    // all other tiles are one/chunk
            expanded = BLOCK*4;
        else if (chunk<STARTTILE32)
            expanded = MASKBLOCK*4;
        else if (chunk<STARTTILE32M)
            expanded = BLOCK*16;
        else
            expanded = MASKBLOCK*16;
    }
    else
    {
        //
        // everything else has an explicit size longword
        //
        expanded = *source++;
        compressed -= 4;
    }

    //
    // allocate final space, decompress it, and free bigbuffer
    // Sprites need to have shifts made and various other junk
    //
    grsegs[chunk]=(byte *) malloc(expanded);
    CHECKMALLOCRESULT(grsegs[chunk]);
    CAL_HuffExpand((byte *) source, compressed, grsegs[chunk], expanded, grhuffman);
}


/*
======================
=
= CA_CacheGrChunk
=
= Makes sure a given chunk is in memory, loadiing it if needed
=
======================
*/

void CA_CacheGrChunk (int chunk)
{
    int32_t pos,compressed;
    int32_t *source;
    int  next;

    if (BURGER)
    {
        Burger_MakeChunk (chunk);
        return;
    }

    if (grsegs[chunk])
        return;                             // already in memory

//
// load the chunk into a buffer, either the miscbuffer if it fits, or allocate
// a larger buffer
//
    const int physical = physical_gr_chunk(chunk);
    if (physical == -1)
        return;                             // not in this version

    pos = GRFILEPOS(physical);
    if (pos<0)                              // $FFFFFFFF start is a sparse tile
        return;

    next = physical +1;
    while (GRFILEPOS(next) == -1)           // skip past any sparse tiles
        next++;

    compressed = GRFILEPOS(next)-pos;

    lseek(grhandle,pos,SEEK_SET);

    if (compressed<=BUFFERSIZE)
    {
        if (read(grhandle,bufferseg,compressed) < 0)
        {
            return;
        }
        source = bufferseg;
    }
    else
    {
        source = (int32_t *) malloc(compressed);
        CHECKMALLOCRESULT(source);
        if (read(grhandle,source,compressed) < 0)
        {
            free(source);
            return;
        }
    }

    CAL_ExpandGrChunk (chunk,source,compressed);

    if (compressed>BUFFERSIZE)
        free(source);
}



//==========================================================================

/*
======================
=
= CA_CacheScreen
=
= Decompresses a chunk from disk straight onto the screen
=
======================
*/

void CA_CacheScreen (int chunk)
{
    int32_t    pos,compressed,expanded;
    memptr  bigbufferseg;
    int32_t    *source;
    int             next;
    byte *pic, *vbuf;
    int x, y, scx, scy;
    unsigned i, j;

//
// load the chunk into a buffer
//
    const int physical = physical_gr_chunk(chunk);
    if (physical == -1)
        return;

    pos = GRFILEPOS(physical);
    next = physical +1;
    while (GRFILEPOS(next) == -1)           // skip past any sparse tiles
        next++;
    compressed = GRFILEPOS(next)-pos;

    lseek(grhandle,pos,SEEK_SET);

    bigbufferseg=malloc(compressed);
    CHECKMALLOCRESULT(bigbufferseg);
    if (read(grhandle,bigbufferseg,compressed) < 0)
    {
        free(bigbufferseg);
        return;
    }
    source = (int32_t *) bigbufferseg;

    expanded = *source++;

//
// allocate final space, decompress it, and free bigbuffer
// Sprites need to have shifts made and various other junk
//
    pic = (byte *) calloc(1, 64000);
    CHECKMALLOCRESULT(pic);
    CAL_HuffExpand((byte *) source, compressed - 4, pic, SDL_min(expanded, 64000), grhuffman);

    vbuf = VL_LockSurface(curSurface);
    if(vbuf != NULL)
    {
        for(y = 0; y < (int) screenHeight; y++)
            memset(vbuf + y * curPitch, 0, screenWidth);    // the sides of a wide screen
        vbuf += screenYofs * curPitch + screenXofs;
        for(y = 0, scy = 0; y < 200; y++, scy += scaleFactor)
        {
            for(x = 0, scx = 0; x < 320; x++, scx += scaleFactor)
            {
                byte col = pic[(y * 80 + (x >> 2)) + (x & 3) * 80 * 200];
                for(i = 0; i < scaleFactor; i++)
                    for(j = 0; j < scaleFactor; j++)
                        vbuf[(scy + i) * curPitch + scx + j] = col;
            }
        }
        VL_UnlockSurface(curSurface);
    }
    free(pic);
    free(bigbufferseg);
}

//==========================================================================

/*
======================
=
= CA_CacheMap
=
= WOLF: This is specialized for a 64*64 map size
=
======================
*/

void CA_CacheMap (int mapnum)
{
    int32_t   pos,compressed;
    int       plane;
    word     *dest;
    memptr    bigbufferseg = NULL;
    unsigned  size;
    word     *source;
    word     *buffer2seg;
    int32_t   expanded;

    mapon = mapnum;
    if (BURGER)
    {
        Burger_CacheMap (mapnum);
        return;
    }

//
// load the planes into the allready allocated buffers
//
    size = maparea*2;
    if (!CA_LevelExists (mapnum))
        Quit ("This copy of the game has no level %d.", mapnum + 1);

    for (plane = 0; plane<MAPPLANES; plane++)
    {
        pos = mapheaderseg[mapnum]->planestart[plane];
        compressed = mapheaderseg[mapnum]->planelength[plane];

        dest = mapsegs[plane];

        lseek(maphandle,pos,SEEK_SET);
        if (compressed<=BUFFERSIZE)
            source = (word *) bufferseg;
        else
        {
            bigbufferseg=malloc(compressed);
            CHECKMALLOCRESULT(bigbufferseg);
            source = (word *) bigbufferseg;
        }

        if (read(maphandle,source,compressed) < 0)
        {
            if (bigbufferseg)
            {
                free(bigbufferseg);
            }
            return;
        }
        if (carmacized)
        {
            //
            // unhuffman, then unRLEW
            // The huffman'd chunk has a two byte expanded length first
            // The resulting RLEW chunk also does, even though it's not really
            // needed
            //
            expanded = *source;
            source++;
            buffer2seg = (word *) malloc(expanded);
            CHECKMALLOCRESULT(buffer2seg);
            CAL_CarmackExpand((byte *) source, buffer2seg,expanded);
            CA_RLEWexpand(buffer2seg+1,dest,size,RLEWtag);
            free(buffer2seg);
        }
        else
        {
            //
            // unRLEW, skipping expanded length
            //
            CA_RLEWexpand (source+1,dest,size,RLEWtag);
        }

        free(bigbufferseg);
        bigbufferseg = NULL;
    }
}

//===========================================================================

void CA_CannotOpen(const char *string)
{
    Quit ("Can't open %s!\n", string);
}

// Opens the maps again after the extension has changed. No map is loaded then.
void CA_ReloadMaps (void)
{
    if (maphandle != -1)
        close (maphandle);
    maphandle = -1;
    for (int i = 0; i < NUMMAPS; i++)
    {
        free (mapheaderseg[i]);
        mapheaderseg[i] = NULL;
    }
    for (int i = 0; i < MAPPLANES; i++)
    {
        free (mapsegs[i]);
        mapsegs[i] = NULL;
    }
    CAL_SetupMapFile ();
    mapon = -1;
}

bool CA_LevelExists (int level)
{
    if (BURGER)
        return Burger_LevelExists (level);
    return level >= 0 && level < NUMMAPS && mapheaderseg[level] && mapheaderseg[level]->width == MAPSIZE
           && mapheaderseg[level]->height == MAPSIZE;
}

// Reads the walls of a level from the maps with this extension, without a change of anything else.
bool CA_ReadWalls (const char *ext, int level, word *walls)
{
    char *const headpath = DataFilePath (mheadname, ext), *const mappath = DataFilePath ("gamemaps.", ext);
    memptr head = NULL, maps = NULL;
    struct stat headstat, mapstat;
    bool ok = false;

    if (stat (headpath, &headstat) == 0 && stat (mappath, &mapstat) == 0 && level >= 0
        && headstat.st_size >= 2 + 4 * (level + 1)
        && CA_LoadFile (headpath, &head) && CA_LoadFile (mappath, &maps))
    {
        word tag;
        int32_t offset;
        maptype map;

        memcpy (&tag, head, 2);
        memcpy (&offset, (byte *) head + 2 + 4 * level, 4);
        if (offset > 0 && offset + (long) sizeof(map) <= mapstat.st_size)
        {
            memcpy (&map, (byte *) maps + offset, sizeof(map));
            if (map.width == MAPSIZE && map.height == MAPSIZE && map.planestart[0] > 0
                && map.planestart[0] + (long) map.planelength[0] <= mapstat.st_size)
            {
                word *const source = (word *) (void *) ((byte *) maps + map.planestart[0]);
                const int expanded = *source;
                word *const buffer = (word *) malloc (expanded);

                CHECKMALLOCRESULT(buffer);
                CAL_CarmackExpand ((byte *) (source + 1), buffer, expanded);
                CA_RLEWexpand (buffer + 1, walls, MAPSIZE * MAPSIZE * 2, tag);
                free (buffer);
                ok = true;
            }
        }
    }
    free (head);
    free (maps);
    free (headpath);
    free (mappath);
    return ok;
}
