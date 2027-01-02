// WL_MAIN.C

#ifdef _WIN32
    #include <stdio.h>
    #include <io.h>
#else
    #include <unistd.h>
#endif

#include "wl_def.h"
#include "burger.h"
#include "pc98.h"
#include "port.h"
#include "backup.h"
#include "padglyph.h"
#include "triad.h"
#include <SDL3/SDL_main.h>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
    #define NOMINMAX
    #endif
    #include <windows.h>
#endif


/*
=============================================================================

                             WOLFENSTEIN 3-D

                        An Id Software production

                             by John Carmack

=============================================================================
*/

#ifdef _WIN32
// The drivers of NVIDIA and AMD look for these two in a program. 1 = the faster one if a computer has two graphics chips.
extern "C"
{
    __declspec(dllexport) DWORD NvOptimusEnablement = 1;
    __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

// The player can choose another one in the settings of Windows: System > Display > Graphics
static void ChooseGraphicsChip (void)
{
    wchar_t path[1024], value[512];
    DWORD size = sizeof(value) - sizeof(wchar_t);

    if (!GetModuleFileNameW(NULL, path, lengthof(path)))
        return;
    memset(value, 0, sizeof(value));
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\DirectX\\UserGpuPreferences", path, RRF_RT_REG_SZ, NULL, value, &size) == ERROR_SUCCESS
        && wcsstr(value, L"GpuPreference=1"))
        NvOptimusEnablement = AmdPowerXpressRequestHighPerformance = 0;
}
#endif

extern boolean customsize;
extern byte wolfsignon[], spearsignon[];

/*
=============================================================================

                             LOCAL CONSTANTS

=============================================================================
*/


#define FOCALLENGTH     (0x5700l)               // in global coordinates
#define VIEWGLOBAL      0x10000                 // globals visable flush to wall


/*
=============================================================================

                            GLOBAL VARIABLES

=============================================================================
*/

char    str[80];
int     dirangle[9] = {0,ANGLES/8,2*ANGLES/8,3*ANGLES/8,4*ANGLES/8,
                       5*ANGLES/8,6*ANGLES/8,7*ANGLES/8,ANGLES};

//
// proejection variables
//
fixed    focallength;
unsigned screenofs;
int      viewscreenx, viewscreeny;
int      viewwidth;
int      viewheight;
short    centerx;
int      shootdelta;           // pixels away from centerx a target can be
fixed    scale;
int32_t  heightnumerator;


void    Quit (const char *error,...);

boolean startgame;
boolean loadedgame;
int     mouseadjustment, mouseadjustment_v;

char    configdir[256] = "";

//
// Command line parameter variables
//
boolean param_debugmode = false;
boolean param_nowait = false;
boolean param_demotest = false;
int     param_difficulty = 1;           // default is "normal"
int     param_tedlevel = -1;            // default is not to start a level
int     param_joystickindex = 0;

int     param_samplerate = 44100;
int     param_audiobuffer = -1;

int     param_mission = 0;
static int startmission = 0;            // like param_mission, but without an error if it is not there
const char *param_game = NULL;          // data file extension to use, NULL for automatic
boolean param_ignorenumchunks = false;
boolean always_run = false;

/*
=============================================================================

                            LOCAL VARIABLES

=============================================================================
*/


/*
====================
=
= ReadConfig
=
====================
*/

void ReadConfig(void)
{
    SDMode  sd;
    SMMode  sm;
    SDSMode sds;

    const char *const configpath = ConfigFilePath();

    printf("Config file: %s\n", configpath);

#define read2(a,b,c) if(read(a,b,c)!=(int)(c)){close(file);goto noconfig;}
    const int file = open(configpath, O_RDONLY | O_BINARY);
    if (file != -1)
    {
        //
        // valid config file
        //
        word tmp;
        read2(file,&tmp,sizeof(tmp));
        if(tmp!=0xfefa)
        {
            close(file);
            goto noconfig;
        }
        read2(file,Scores,sizeof(HighScore) * MaxScores);
        for (int i = 0; i < MaxScores; i++)
            Scores[i].name[MaxHighName] = 0;

        int modes[3];
        read2(file,modes,sizeof(modes));
        sd = modes[0] >= sdm_Off && modes[0] <= sdm_AdLib ? (SDMode) modes[0] : sdm_AdLib;
        sm = modes[1] == smm_Off ? smm_Off : smm_AdLib;
        sds = modes[2] >= sds_Off && modes[2] <= sds_SoundBlaster ? (SDSMode) modes[2] : sds_SoundBlaster;

        read2(file,&mouseenabled,sizeof(mouseenabled));
        read2(file,&joystickenabled,sizeof(joystickenabled));
        boolean dummyJoypadEnabled;
        read2(file,&dummyJoypadEnabled,sizeof(dummyJoypadEnabled));
        boolean dummyJoystickProgressive;
        read2(file,&dummyJoystickProgressive,sizeof(dummyJoystickProgressive));
        int dummyJoystickPort = 0;
        read2(file,&dummyJoystickPort,sizeof(dummyJoystickPort));

        read2(file,dirscan,sizeof(dirscan));
        read2(file,buttonscan,sizeof(buttonscan));
        read2(file,buttonmouse,sizeof(buttonmouse));
        read2(file,buttonjoy,sizeof(buttonjoy));
        // Before 1.2.0 Y and the directional pad changed the weapon as well, now they have other uses.
        if (buttonjoy[3] == bt_nextweapon && buttonjoy[5] == bt_nextweapon)
            buttonjoy[3] = bt_nobutton;
        for (int i = 12; i < 16; i++)
            if (buttonjoy[i] >= bt_readyknife && buttonjoy[i] <= bt_readychaingun)
                buttonjoy[i] = bt_nobutton;

        read2(file,&viewsize,sizeof(viewsize));
        read2(file,&mouseadjustment,sizeof(mouseadjustment));

        // In case the file is damaged
        for (int i = 0; i < (int) lengthof(buttonmouse); i++)
            if (buttonmouse[i] < bt_nobutton || buttonmouse[i] >= NUMBUTTONS)
                buttonmouse[i] = bt_nobutton;
        for (int i = 0; i < (int) lengthof(buttonjoy); i++)
            if (buttonjoy[i] < bt_nobutton || buttonjoy[i] >= NUMBUTTONS)
                buttonjoy[i] = bt_nobutton;

        // [FG] vertical mouse sensitivity
        if (read(file,&mouseadjustment_v,sizeof(mouseadjustment_v))<0)
        {
            mouseadjustment_v = mouseadjustment;
        }

        // [FG] toggle always run
        if (read(file,&always_run,sizeof(always_run))<0)
        {
            always_run = false;
        }

        // [FG] toggle crosshair
        if (read(file,&crosshair,sizeof(crosshair))<0)
        {
            crosshair = false;
        }

        // The modern keys, the files before 1.3.0 end here
        controlset_t modern;
        if (read(file,&modern,sizeof(modern)) == (int) sizeof(modern))
        {
            othercontrols = modern;
            for (int i = 0; i < (int) lengthof(modern.mouse); i++)
                if (modern.mouse[i] < bt_nobutton || modern.mouse[i] >= NUMBUTTONS)
                    othercontrols.mouse[i] = bt_nobutton;
        }

        close(file);
#undef read2

        if ((sd == sdm_AdLib || sm == smm_AdLib) && !AdLibPresent
                && !SoundBlasterPresent)
        {
            sd = sdm_PC;
            sm = smm_Off;
        }

        if ((sds == sds_SoundBlaster && !SoundBlasterPresent))
            sds = sds_Off;

        // make sure values are correct

        if(mouseenabled) mouseenabled=true;
        if(joystickenabled) joystickenabled=true;

        if (!MousePresent)
            mouseenabled = false;
        if(mouseadjustment<0) mouseadjustment=0;
        else if(mouseadjustment>9) mouseadjustment=9;
        if(mouseadjustment_v<0) mouseadjustment_v=0;
        else if(mouseadjustment_v>9) mouseadjustment_v=9;

        if(viewsize<4) viewsize=4;
        else if(viewsize>21) viewsize=21;

        always_run = !!always_run;
        crosshair = !!crosshair;

        MainMenu[viewscores].active=1;
        MainItems.curpos=0;
    }
    else
    {
        //
        // no config file, so select by hardware
        //
noconfig:
        if (SoundBlasterPresent || AdLibPresent)
        {
            sd = sdm_AdLib;
            sm = smm_AdLib;
        }
        else
        {
            sd = sdm_PC;
            sm = smm_Off;
        }

        if (SoundBlasterPresent)
            sds = sds_SoundBlaster;
        else
            sds = sds_Off;

        if (MousePresent)
            mouseenabled = true;

        // Enabled even without a pad, it may be switched on later.
        joystickenabled = true;

        viewsize = 19;                          // start with a good size
        mouseadjustment_v=mouseadjustment=5;
        always_run = false;
        crosshair = false;
    }

    if (port_moderncontrols)
        Controls_Swap ();

    SD_SetMusicMode (sm);
    SD_SetSoundMode (sd);
    SD_SetDigiDevice (sds);
}

/*
====================
=
= WriteConfig
=
====================
*/

void WriteConfig(void)
{
    const char *const configpath = ConfigFilePath();

    if (port_moderncontrols)
        Controls_Swap ();                   // the keys of 1992 have the place that they always had

#define write2(a,b,c) if(write(a,b,c)<0){close(file);return;}
    const int file = open(configpath, O_CREAT | O_WRONLY | O_BINARY, 0644);
    if (file != -1)
    {
        word tmp=0xfefa;
        write2(file,&tmp,sizeof(tmp));
        write2(file,Scores,sizeof(HighScore) * MaxScores);

        write2(file,&SoundMode,sizeof(SoundMode));
        write2(file,&MusicMode,sizeof(MusicMode));
        write2(file,&DigiMode,sizeof(DigiMode));

        write2(file,&mouseenabled,sizeof(mouseenabled));
        write2(file,&joystickenabled,sizeof(joystickenabled));
        boolean dummyJoypadEnabled = false;
        write2(file,&dummyJoypadEnabled,sizeof(dummyJoypadEnabled));
        boolean dummyJoystickProgressive = false;
        write2(file,&dummyJoystickProgressive,sizeof(dummyJoystickProgressive));
        int dummyJoystickPort = 0;
        write2(file,&dummyJoystickPort,sizeof(dummyJoystickPort));

        write2(file,dirscan,sizeof(dirscan));
        write2(file,buttonscan,sizeof(buttonscan));
        write2(file,buttonmouse,sizeof(buttonmouse));
        write2(file,buttonjoy,sizeof(buttonjoy));

        write2(file,&viewsize,sizeof(viewsize));
        write2(file,&mouseadjustment,sizeof(mouseadjustment));

        // [FG] vertical mouse sensitivity
        write2(file,&mouseadjustment_v,sizeof(mouseadjustment_v));

        // [FG] toggle always run
        write2(file,&always_run,sizeof(always_run));

        // [FG] toggle crosshair
        write2(file,&crosshair,sizeof(crosshair));

        write2(file,&othercontrols,sizeof(othercontrols));

        close(file);
    }
#undef write2

    if (port_moderncontrols)
        Controls_Swap ();
}


//===========================================================================

/*
=====================
=
= NewGame
=
= Set up new game to start from the beginning
=
=====================
*/

void NewGame (int difficulty,int episode)
{
    memset (&gamestate,0,sizeof(gamestate));
    gamestate.difficulty = difficulty;
    gamestate.weapon = gamestate.bestweapon
            = gamestate.chosenweapon = wp_pistol;
    gamestate.health = 100;
    gamestate.ammo = STARTAMMO;
    gamestate.lives = 3;
    gamestate.nextextra = EXTRAPOINTS;
    gamestate.episode=episode;
    if (BURGER)
    {
        Burger_NewGame ();
        gamestate.lives = 2;                // without the one that is played
        if (MACGAME)
            godmode = false;                    // belongs to the game there
        else
            Snes_ForgetPassword ();
    }

    startgame = true;
}

//===========================================================================

void DiskFlopAnim(int x,int y)
{
    static int8_t which=0;
    static Uint64 last;
    // As slow as a disk of 1992, see EndLSAction()
    if ((!x && !y) || SDL_GetTicks() - last < 70)
        return;
    last = SDL_GetTicks();
    VWB_DrawPic(x,y,C_DISKLOADING1PIC+which);
    VW_UpdateScreen();
    which^=1;
}


int32_t DoChecksum(byte *source,unsigned size,int32_t checksum)
{
    unsigned i;

    for (i=0;i<size-1;i++)
    checksum += source[i]^source[i+1];

    return checksum;
}


/*
==================
=
= SaveTheGame
=
==================
*/

boolean SaveTheGame(FILE *file,int x,int y)
{
    int checksum;
    objtype *ob;
    objtype nullobj;
    statobj_t nullstat;

/*    if (_dos_getdiskfree(0,&dfree))
        Quit("Error in _dos_getdiskfree call");

    avail = (int32_t)dfree.avail_clusters *
                  dfree.bytes_per_sector *
                  dfree.sectors_per_cluster;

    size = 0;
    for (ob = player; ob ; ob=ob->next)
        size += sizeof(*ob);
    size += sizeof(nullobj);

    size += sizeof(gamestate) +
            sizeof(LRstruct)*LRpack +
            sizeof(tilemap) +
            sizeof(actorat) +
            sizeof(laststatobj) +
            sizeof(statobjlist) +
            sizeof(doorposition) +
            sizeof(pwallstate) +
            sizeof(pwalltile) +
            sizeof(pwallx) +
            sizeof(pwally) +
            sizeof(pwalldir) +
            sizeof(pwallpos);

    if (avail < size)
    {
        Message(STR_NOSPACE1"\n"STR_NOSPACE2);
        return false;
    }*/

    checksum = 0;

    DiskFlopAnim(x,y);
    fwrite(&gamestate,sizeof(gamestate),1,file);
    checksum = DoChecksum((byte *)&gamestate,sizeof(gamestate),checksum);

    DiskFlopAnim(x,y);
    fwrite(&LevelRatios[0],sizeof(LRstruct)*LRpack,1,file);
    checksum = DoChecksum((byte *)&LevelRatios[0],sizeof(LRstruct)*LRpack,checksum);

    DiskFlopAnim(x,y);
    fwrite(tilemap,sizeof(tilemap),1,file);
    checksum = DoChecksum((byte *)tilemap,sizeof(tilemap),checksum);
    DiskFlopAnim(x,y);

    int i;
    for(i=0;i<MAPSIZE;i++)
    {
        for(int j=0;j<MAPSIZE;j++)
        {
            word actnum;
            objtype *objptr=actorat[i][j];
            if(ISPOINTER(objptr))
                actnum=0x8000 | (word)(objptr-objlist);
            else
                actnum=(word)(uintptr_t)objptr;
            fwrite(&actnum,sizeof(actnum),1,file);
            checksum = DoChecksum((byte *)&actnum,sizeof(actnum),checksum);
        }
    }

    for (i=0;i<NUMAREAS;i++)
        fwrite (areaconnect[i],NUMAREAS,1,file);
    fwrite (areabyplayer,sizeof(areabyplayer[0])*NUMAREAS,1,file);

    // player object needs special treatment as it's in WL_AGENT.CPP and not in
    // WL_ACT2.CPP which could cause problems for the relative addressing

    ob = player;
    DiskFlopAnim(x,y);
    memcpy(&nullobj,ob,sizeof(nullobj));
    nullobj.state=(statetype *) (intptr_t) gamelayout->statemap[nullobj.state-states]; // number in the former separate build
    fwrite(&nullobj,sizeof(nullobj),1,file);
    ob = ob->next;

    DiskFlopAnim(x,y);
    for (; ob ; ob=ob->next)
    {
        memcpy(&nullobj,ob,sizeof(nullobj));
        nullobj.state=(statetype *) (intptr_t) gamelayout->statemap[nullobj.state-states]; // number in the former separate build
        fwrite(&nullobj,sizeof(nullobj),1,file);
    }
    nullobj.active = ac_badobject;          // end of file marker
    DiskFlopAnim(x,y);
    fwrite(&nullobj,sizeof(nullobj),1,file);

    DiskFlopAnim(x,y);
    word laststatobjnum=(word) (laststatobj-statobjlist);
    fwrite(&laststatobjnum,sizeof(laststatobjnum),1,file);
    checksum = DoChecksum((byte *)&laststatobjnum,sizeof(laststatobjnum),checksum);

    DiskFlopAnim(x,y);
    for(i=0;i<MAXSTATS;i++)
    {
        memcpy(&nullstat,statobjlist+i,sizeof(nullstat));
        if (nullstat.shapenum >= 0)
            nullstat.shapenum = gamelayout->sprmap[nullstat.shapenum];  // number in the former separate build
        nullstat.visspot=(byte *) ((uintptr_t) nullstat.visspot-(uintptr_t)spotvis);
        fwrite(&nullstat,sizeof(nullstat),1,file);
        checksum = DoChecksum((byte *)&nullstat,sizeof(nullstat),checksum);
    }

    DiskFlopAnim(x,y);
    fwrite (doorposition,sizeof(doorposition),1,file);
    checksum = DoChecksum((byte *)doorposition,sizeof(doorposition),checksum);
    DiskFlopAnim(x,y);
    fwrite (doorobjlist,sizeof(doorobjlist),1,file);
    checksum = DoChecksum((byte *)doorobjlist,sizeof(doorobjlist),checksum);

    DiskFlopAnim(x,y);
    fwrite (&pwallstate,sizeof(pwallstate),1,file);
    checksum = DoChecksum((byte *)&pwallstate,sizeof(pwallstate),checksum);
    fwrite (&pwalltile,sizeof(pwalltile),1,file);
    checksum = DoChecksum((byte *)&pwalltile,sizeof(pwalltile),checksum);
    fwrite (&pwallx,sizeof(pwallx),1,file);
    checksum = DoChecksum((byte *)&pwallx,sizeof(pwallx),checksum);
    fwrite (&pwally,sizeof(pwally),1,file);
    checksum = DoChecksum((byte *)&pwally,sizeof(pwally),checksum);
    fwrite (&pwalldir,sizeof(pwalldir),1,file);
    checksum = DoChecksum((byte *)&pwalldir,sizeof(pwalldir),checksum);
    fwrite (&pwallpos,sizeof(pwallpos),1,file);
    checksum = DoChecksum((byte *)&pwallpos,sizeof(pwallpos),checksum);

    //
    // WRITE OUT CHECKSUM
    //
    fwrite (&checksum,sizeof(checksum),1,file);

    fwrite (&lastgamemusicoffset,sizeof(lastgamemusicoffset),1,file);
    Map_Save (file);
    Burger_Save (file);
    Mission_Save (file);

    return(true);
}

//===========================================================================

// Converts a state number of a savegame to the state, or returns NULL if there is no such state.
static statetype *legacystate (const statetype *saved)
{
    const size_t index = (size_t) saved;

    if (index >= (size_t) gamelayout->numlegacystates)
        return NULL;

    return &states[gamelayout->stateinv[index]];
}

// Looks through a whole saved game before anything of the current game is changed. A file that is damaged or
// from another version of the game would crash the game later.
static bool validsave (FILE *file)
{
    const long position = ftell (file);
    const int lastweapon = BURGER ? wp_launcher : wp_chaingun;
    gametype gs;
    word number;
    objtype ob;
    statobj_t stat;
    doorobj_t doors[MAXDOORS];
    int actors = 0, i;
    bool valid = false;

    if (!fread (&gs,sizeof(gs),1,file) || gs.episode < 0 || gs.mapon < 0 || !CA_LevelExists (gs.mapon+EPISODELEVELS*gs.episode)
        || gs.difficulty < gd_baby || gs.difficulty > gd_hard || gs.health < 0 || gs.health > 100
        || gs.faceframe < 0 || gs.faceframe > 3 || gs.weapon < wp_none || gs.weapon > lastweapon
        || gs.bestweapon < wp_none || gs.bestweapon > lastweapon
        || gs.chosenweapon < wp_none || gs.chosenweapon > lastweapon)
        goto done;
    if (fseek (file,sizeof(LRstruct)*LRpack+sizeof(tilemap),SEEK_CUR))
        goto done;
    for (i=0;i<MAPSIZE*MAPSIZE;i++)
        if (!fread (&number,sizeof(number),1,file) || ((number & 0x8000) && (number & 0x7fff) >= MAXACTORS))
            goto done;
    if (fseek (file,NUMAREAS*NUMAREAS+sizeof(areabyplayer[0])*NUMAREAS,SEEK_CUR))
        goto done;
    do
    {
        if (!fread (&ob,sizeof(ob),1,file))
            goto done;
        if (ob.active != ac_badobject
            && (++actors > MAXACTORS || !legacystate (ob.state) || ob.tilex >= MAPSIZE || ob.tiley >= MAPSIZE))
            goto done;
    } while (ob.active != ac_badobject || !actors);
    if (!fread (&number,sizeof(number),1,file) || number > MAXSTATS)
        goto done;
    for (i=0;i<MAXSTATS;i++)
        if (!fread (&stat,sizeof(stat),1,file) || stat.shapenum >= gamelayout->numphysprites
            || (stat.shapenum >= 0 && gamelayout->sprinv[stat.shapenum] == -1)
            || (i < number && (uintptr_t) stat.visspot >= sizeof(spotvis)))
            goto done;
    if (fseek (file,sizeof(doorposition),SEEK_CUR) || !fread (doors,sizeof(doors),1,file))
        goto done;
    for (i=0;i<MAXDOORS;i++)
        if (doors[i].tilex >= MAPSIZE || doors[i].tiley >= MAPSIZE)
            goto done;
    valid = true;

done:
    fseek (file,position,SEEK_SET);
    return valid;
}

/*
==================
=
= LoadTheGame
=
= Returns false and leaves the current game alone if the file is no good
=
==================
*/

boolean LoadTheGame(FILE *file,int x,int y)
{
    int32_t checksum,oldchecksum;
    objtype nullobj;
    statobj_t nullstat;
    int actnum=0, i;
    const int oldmission = mission;

    checksum = 0;

    if (!Mission_Load (file))
    {
        Message ("This saved game is from\na mission that is\nnot installed.");
        IN_ClearKeysDown ();
        IN_Ack ();
        loadedgame = false;
        return false;
    }

    if (!validsave (file))
    {
        Mission_Switch (oldmission);
        goto fail;
    }

#define fread2(a,b,c,d) if(!fread(a,b,c,d)){goto fail;}
    DiskFlopAnim(x,y);
    fread2 (&gamestate,sizeof(gamestate),1,file);
    checksum = DoChecksum((byte *)&gamestate,sizeof(gamestate),checksum);
    if (SNESGAME)                               // games from before it had its own three skills, the beta has none
        gamestate.difficulty = Snes_IsBeta () ? (int) gd_easy : SDL_min (gamestate.difficulty, (int) gd_medium);

    DiskFlopAnim(x,y);
    fread2 (&LevelRatios[0],sizeof(LRstruct)*LRpack,1,file);
    checksum = DoChecksum((byte *)&LevelRatios[0],sizeof(LRstruct)*LRpack,checksum);

    DiskFlopAnim(x,y);
    SetupGameLevel ();

    DiskFlopAnim(x,y);
    fread2 (tilemap,sizeof(tilemap),1,file);
    checksum = DoChecksum((byte *)tilemap,sizeof(tilemap),checksum);

    DiskFlopAnim(x,y);

    for(i=0;i<MAPSIZE;i++)
    {
        for(int j=0;j<MAPSIZE;j++)
        {
            fread2 (&actnum,sizeof(word),1,file);
            checksum = DoChecksum((byte *) &actnum,sizeof(word),checksum);
            if(actnum&0x8000)
                actorat[i][j]=objlist+(actnum&0x7fff);
            else
                actorat[i][j]=(objtype *)(uintptr_t) actnum;
        }
    }

    for (i=0;i<NUMAREAS;i++)
        fread2 (areaconnect[i],NUMAREAS,1,file);
    fread2 (areabyplayer,sizeof(areabyplayer[0])*NUMAREAS,1,file);

    InitActorList ();
    DiskFlopAnim(x,y);
    fread2 (player,sizeof(*player),1,file);
    player->state = legacystate (player->state);
    if (!player->state) goto fail; // [FG] detect unsupported savegame format

    while (1)
    {
        DiskFlopAnim(x,y);
        fread2 (&nullobj,sizeof(nullobj),1,file);
        if (nullobj.active == ac_badobject)
            break;
        GetNewActor ();
        nullobj.state = legacystate (nullobj.state);
        if (!nullobj.state) goto fail; // [FG] detect unsupported savegame format
        // don't copy over the links
        memcpy (newobj,&nullobj,sizeof(nullobj)-8);
    }

    DiskFlopAnim(x,y);
    word laststatobjnum;
    fread2 (&laststatobjnum,sizeof(laststatobjnum),1,file);
    laststatobj=statobjlist+laststatobjnum;
    checksum = DoChecksum((byte *)&laststatobjnum,sizeof(laststatobjnum),checksum);

    DiskFlopAnim(x,y);
    for(i=0;i<MAXSTATS;i++)
    {
        fread2(&nullstat,sizeof(nullstat),1,file);
        checksum = DoChecksum((byte *)&nullstat,sizeof(nullstat),checksum);
        if (nullstat.shapenum >= 0)
        {
            if (nullstat.shapenum >= gamelayout->numphysprites || gamelayout->sprinv[nullstat.shapenum] == -1)
                goto fail;
            nullstat.shapenum = gamelayout->sprinv[nullstat.shapenum];
        }
        nullstat.visspot=(byte *) ((uintptr_t)nullstat.visspot+(uintptr_t)spotvis);
        memcpy(statobjlist+i,&nullstat,sizeof(nullstat));
    }

    DiskFlopAnim(x,y);
    fread2 (doorposition,sizeof(doorposition),1,file);
    checksum = DoChecksum((byte *)doorposition,sizeof(doorposition),checksum);
    DiskFlopAnim(x,y);
    fread2 (doorobjlist,sizeof(doorobjlist),1,file);
    checksum = DoChecksum((byte *)doorobjlist,sizeof(doorobjlist),checksum);

    DiskFlopAnim(x,y);
    fread2 (&pwallstate,sizeof(pwallstate),1,file);
    checksum = DoChecksum((byte *)&pwallstate,sizeof(pwallstate),checksum);
    fread2 (&pwalltile,sizeof(pwalltile),1,file);
    checksum = DoChecksum((byte *)&pwalltile,sizeof(pwalltile),checksum);
    fread2 (&pwallx,sizeof(pwallx),1,file);
    checksum = DoChecksum((byte *)&pwallx,sizeof(pwallx),checksum);
    fread2 (&pwally,sizeof(pwally),1,file);
    checksum = DoChecksum((byte *)&pwally,sizeof(pwally),checksum);
    fread2 (&pwalldir,sizeof(pwalldir),1,file);
    checksum = DoChecksum((byte *)&pwalldir,sizeof(pwalldir),checksum);
    fread2 (&pwallpos,sizeof(pwallpos),1,file);
    checksum = DoChecksum((byte *)&pwallpos,sizeof(pwallpos),checksum);

    if (gamestate.secretcount)      // assign valid floorcodes under moved pushwalls
    {
        word *map, *obj; word tile, sprite;
        map = mapsegs[0]; obj = mapsegs[1];
        for (y=0;y<mapheight;y++)
            for (x=0;x<mapwidth;x++)
            {
                tile = *map++; sprite = *obj++;
                if (sprite == PUSHABLETILE && !tilemap[x][y]
                    && (tile < AREATILE || tile >= (AREATILE+NUMMAPS)))
                {
                    if (*map >= AREATILE)
                        tile = *map;
                    if (*(map-1-mapwidth) >= AREATILE)
                        tile = *(map-1-mapwidth);
                    if (*(map-1+mapwidth) >= AREATILE)
                        tile = *(map-1+mapwidth);
                    if ( *(map-2) >= AREATILE)
                        tile = *(map-2);

                    *(map-1) = tile; *(obj-1) = 0;
                }
            }
    }

    Thrust(0,0);    // set player->areanumber to the floortile you're standing on

    fread2 (&oldchecksum,sizeof(oldchecksum),1,file);

    fread2 (&lastgamemusicoffset,sizeof(lastgamemusicoffset),1,file);
    if(lastgamemusicoffset<0) lastgamemusicoffset=0;
    Map_Load (file);
    Burger_Load (file);
#undef fread2


    if (oldchecksum != checksum)
    {
        Message(STR_SAVECHT1"\n"
                STR_SAVECHT2"\n"
                STR_SAVECHT3"\n"
                STR_SAVECHT4);

        IN_ClearKeysDown();
        IN_Ack();

        gamestate.oldscore = gamestate.score = 0;
        gamestate.lives = 1;
        gamestate.weapon =
            gamestate.chosenweapon =
            gamestate.bestweapon = wp_pistol;
        gamestate.ammo = 8;
    }

    return true;

// [FG] detect unsupported savegame format
fail:
	Message("This saved game is damaged\nor from another version.");

	IN_ClearKeysDown();
	IN_Ack();

	loadedgame = false;

	return false;
}

//===========================================================================

/*
==========================
=
= ShutdownId
=
= Shuts down all ID_?? managers
=
==========================
*/

void ShutdownId (void)
{
    US_Shutdown ();         // This line is completely useless...
    SD_Shutdown ();
    PM_Shutdown ();
    IN_Shutdown ();
    VW_Shutdown ();
    CA_Shutdown ();

    // Quit SDL while the GL driver is still alive.
    SDL_Quit();
}


//===========================================================================

/*
==================
=
= BuildTables
=
= Calculates:
=
= scale                 projection constant
= sintable/costable     overlapping fractional tables
=
==================
*/

const float radtoint = (float)(FINEANGLES/2/PI);

void BuildTables (void)
{
    //
    // calculate fine tangents
    //

    int i;
    for(i=0;i<FINEANGLES/8;i++)
    {
        double tang=tan((i+0.5)/radtoint);
        finetangent[i]=(int32_t)(tang*GLOBAL1);
        finetangent[FINEANGLES/4-1-i]=(int32_t)((1/tang)*GLOBAL1);
    }

    //
    // costable overlays sintable with a quarter phase shift
    // ANGLES is assumed to be divisable by four
    //

    float angle=0;
    float anglestep=(float)(PI/2/ANGLEQUAD);
    for(i=0; i<ANGLEQUAD; i++)
    {
        fixed value=(int32_t)(GLOBAL1*sin(angle));
        sintable[i]=sintable[i+ANGLES]=sintable[ANGLES/2-i]=value;
        sintable[ANGLES-i]=sintable[ANGLES/2+i]=-value;
        angle+=anglestep;
    }
    sintable[ANGLEQUAD] = 65536;
    sintable[3*ANGLEQUAD] = -65536;

}

//===========================================================================


/*
====================
=
= CalcProjection
=
= Uses focallength
=
====================
*/

// Width of the part of the view that a 4:3 screen shows
// The status bar of the Super Nintendo is 32 of the 192 lines that the view and the bar have together
int StatusHeight (void)
{
    return SNESGAME ? (int) (screenHeight / 12.0 + 0.5) * 2 : (int) scaleFactor * STATUSLINES;
}

// The view of the Super Nintendo has 224x160 pixels, they are 8/7 times as wide as high
static double viewratio (void)
{
    return SNESGAME ? 160 * 7 / (224 * 8 * 1.2) : HEIGHTRATIO;
}

int ProjectionWidth (void)
{
    return screenXofs ? (int) ((int64_t) viewwidth * 320 * scaleFactor / screenWidth) : viewwidth;
}

void CalcProjection (int32_t focal)
{
    int     i;
    int    intang;
    float   angle;
    double  tang;
    int     halfview;
    double  facedist;

    focallength = focal;
    facedist = focal+MINDIST;
    if (BURGER)
    {
        // The view starts at the player and not behind him. The Macintosh shows 90 degrees, the Super Nintendo 64.
        focallength = 0;
        facedist = SNESGAME ? VIEWGLOBAL * 0.8 : VIEWGLOBAL * 0.5;
    }
    halfview = viewwidth/2;                                 // half view in pixels

    // A wide screen shows more at the sides, everything keeps its size
    const int projwidth = ProjectionWidth();

    //
    // calculate scale value for vertical height calculations
    // and sprite x calculations
    //
    scale = (fixed) (projwidth/2*facedist/(VIEWGLOBAL/2));

    //
    // divide heightnumerator by a posts distance to get the posts height for
    // the heightbuffer.  The pixel height is height>>2
    //
    heightnumerator = (TILEGLOBAL*scale)>>6;
    if (BURGER)
        heightnumerator = (int32_t) (TILEGLOBAL / 64 * (projwidth / 2 * (SNESGAME ? 1.12 : 1.125)));    // the height of a wall one tile away

    //
    // calculate the angle offset from view angle of each pixel's ray
    //

    for (i=0;i<halfview;i++)
    {
        // start 1/2 pixel over, so viewangle bisects two middle pixels
        tang = (int32_t)i*VIEWGLOBAL/projwidth/facedist;
        angle = (float) atan(tang);
        intang = (int) (angle*radtoint);
        // Rounded down on both sides, the strip in the middle is twice as wide as the others and stands out on a
        // wall. The demos of the DOS versions depend on it.
        if (BURGER)
            intang = (int) lround (atan ((i + 0.5) * VIEWGLOBAL / projwidth / facedist) * radtoint);
        pixelangle[halfview-1-i] = intang;
        pixelangle[halfview+i] = -intang;
    }
}



//===========================================================================

/*
===================
=
= SetupWalls
=
= Map tile values to scaled pics
=
===================
*/

void SetupWalls (void)
{
    int     i;

    horizwall[0]=0;
    vertwall[0]=0;

    for (i=1;i<MAXWALLTILES;i++)
    {
        horizwall[i]=(i-1)*2;
        vertwall[i]=(i-1)*2+1;
    }
}

//===========================================================================

/*
==========================
=
= SignonScreen
=
==========================
*/

void SignonScreen (void)                        // VGA version
{
    byte *const signon = gamelayout->spear ? spearsignon : wolfsignon;

    VL_SetVGAPlaneMode ();
    if (BURGER)
    {
        VL_ClearScreen (0);
        VW_UpdateScreen ();
        Burger_Setup ();
        VL_SetPalette (gamepal, true);
        return;
    }

    if (PC98)
    {
        // The Japanese version has no such screen
        VL_ClearScreen (0);
        VW_UpdateScreen ();
        return;
    }

    LoadSignon (signon);
    VL_MungePic (signon,320,200);
    VL_MemToScreen (signon,320,200,0,0);
}


/*
==========================
=
= FinishSignon
=
==========================
*/

void FinishSignon (void)
{
    if (BURGER || PC98)
        return;
    if (!gamelayout->spear)
    {
        VW_Bar (0,189,300,11,VL_GetPixel(screenXofs,0));
        WindowX = 0;
        WindowW = 320;
        PrintY = 190;

        SETFONTCOLOR(14,4);

        US_CPrint (IN_PadActive() ? "Press " PAD_A : "Press a key");

        VH_UpdateScreen();

        if (!param_nowait)
            IN_Ack ();

        VW_Bar (0,189,300,11,VL_GetPixel(screenXofs,0));

        PrintY = 190;
        SETFONTCOLOR(10,4);

        US_CPrint ("Working...");

        VH_UpdateScreen();

        SETFONTCOLOR(0,15);
    }
    else
    {
        VH_UpdateScreen();

        if (!param_nowait)
            VW_WaitVBL(3*70);
    }
}

//===========================================================================

/*
=====================
=
= InitDigiMap
=
=====================
*/

// channel mapping:
//  -1: any non reserved channel
//   0: player weapons
//   1: boss weapons

static const int wolfdigimap[] =
    {
        // These first sounds are in the upload version
        HALTSND,                0,  -1,
        DOGBARKSND,             1,  -1,
        CLOSEDOORSND,           2,  -1,
        OPENDOORSND,            3,  -1,
        ATKMACHINEGUNSND,       4,   0,
        ATKPISTOLSND,           5,   0,
        ATKGATLINGSND,          6,   0,
        SCHUTZADSND,            7,  -1,
        GUTENTAGSND,            8,  -1,
        MUTTISND,               9,  -1,
        BOSSFIRESND,            10,  1,
        SSFIRESND,              11, -1,
        DEATHSCREAM1SND,        12, -1,
        DEATHSCREAM2SND,        13, -1,
        DEATHSCREAM3SND,        13, -1,
        TAKEDAMAGESND,          14, -1,
        PUSHWALLSND,            15, -1,

        LEBENSND,               20, -1,
        NAZIFIRESND,            21, -1,
        SLURPIESND,             22, -1,

        YEAHSND,                32, -1,

        LASTSOUND
    };

static const int wolffulldigimap[] =
    {
        // These are in all other episodes
        DOGDEATHSND,            16, -1,
        AHHHGSND,               17, -1,
        DIESND,                 18, -1,
        EVASND,                 19, -1,

        TOT_HUNDSND,            23, -1,
        MEINGOTTSND,            24, -1,
        SCHABBSHASND,           25, -1,
        HITLERHASND,            26, -1,
        SPIONSND,               27, -1,
        NEINSOVASSND,           28, -1,
        DOGATTACKSND,           29, -1,
        LEVELDONESND,           30, -1,
        MECHSTEPSND,            31, -1,

        SCHEISTSND,             33, -1,
        DEATHSCREAM4SND,        34, -1,         // AIIEEE
        DEATHSCREAM5SND,        35, -1,         // DEE-DEE
        DONNERSND,              36, -1,         // EPISODE 4 BOSS DIE
        EINESND,                37, -1,         // EPISODE 4 BOSS SIGHTING
        ERLAUBENSND,            38, -1,         // EPISODE 6 BOSS SIGHTING
        DEATHSCREAM6SND,        39, -1,         // FART
        DEATHSCREAM7SND,        40, -1,         // GASP
        DEATHSCREAM8SND,        41, -1,         // GUH-BOY!
        DEATHSCREAM9SND,        42, -1,         // AH GEEZ!
        KEINSND,                43, -1,         // EPISODE 5 BOSS SIGHTING
        MEINSND,                44, -1,         // EPISODE 6 BOSS DIE
        ROSESND,                45, -1,         // EPISODE 5 BOSS DIE

        LASTSOUND
    };

static const int speardigimap[] =
    {
        HALTSND,                0,  -1,
        CLOSEDOORSND,           2,  -1,
        OPENDOORSND,            3,  -1,
        ATKMACHINEGUNSND,       4,   0,
        ATKPISTOLSND,           5,   0,
        ATKGATLINGSND,          6,   0,
        SCHUTZADSND,            7,  -1,
        BOSSFIRESND,            8,   1,
        SSFIRESND,              9,  -1,
        DEATHSCREAM1SND,        10, -1,
        DEATHSCREAM2SND,        11, -1,
        TAKEDAMAGESND,          12, -1,
        PUSHWALLSND,            13, -1,
        AHHHGSND,               15, -1,
        LEBENSND,               16, -1,
        NAZIFIRESND,            17, -1,
        SLURPIESND,             18, -1,
        LEVELDONESND,           22, -1,
        DEATHSCREAM4SND,        23, -1,         // AIIEEE
        DEATHSCREAM3SND,        23, -1,         // DOUBLY-MAPPED!!!
        DEATHSCREAM5SND,        24, -1,         // DEE-DEE
        DEATHSCREAM6SND,        25, -1,         // FART
        DEATHSCREAM7SND,        26, -1,         // GASP
        DEATHSCREAM8SND,        27, -1,         // GUH-BOY!
        DEATHSCREAM9SND,        28, -1,         // AH GEEZ!
        GETGATLINGSND,          38, -1,         // Got Gat replacement

        LASTSOUND
    };

static const int spearfulldigimap[] =
    {
        DOGBARKSND,             1,  -1,
        DOGDEATHSND,            14, -1,
        SPIONSND,               19, -1,
        NEINSOVASSND,           20, -1,
        DOGATTACKSND,           21, -1,
        TRANSSIGHTSND,          29, -1,         // Trans Sight
        TRANSDEATHSND,          30, -1,         // Trans Death
        WILHELMSIGHTSND,        31, -1,         // Wilhelm Sight
        WILHELMDEATHSND,        32, -1,         // Wilhelm Death
        UBERDEATHSND,           33, -1,         // Uber Death
        KNIGHTSIGHTSND,         34, -1,         // Death Knight Sight
        KNIGHTDEATHSND,         35, -1,         // Death Knight Death
        ANGELSIGHTSND,          36, -1,         // Angel Sight
        ANGELDEATHSND,          37, -1,         // Angel Death
        GETSPEARSND,            39, -1,         // Got Spear replacement
        LASTSOUND
    };

// Registers the digitized sounds of one map list.
static void initdigimap (const int *map)
{
    for (; *map != LASTSOUND; map += 3)
    {
        DigiMap[map[0]] = map[1];
        DigiChannel[map[1]] = map[2];
        SD_PrepareSound(map[1]);
    }
}

void InitDigiMap (void)
{
    if (BURGER)
    {
        for (int i = 0; i < NUMBSOUNDS; i++)
            SD_PrepareSound (i);
    }
    else if (gamelayout->spear)
    {
        initdigimap (speardigimap);
        if (!gamelayout->spear_demo)
        {
            initdigimap (spearfulldigimap);
        }
    }
    else if (PROTO)
        initdigimap (Proto_DigiMap ());
    else
    {
        initdigimap (wolfdigimap);
        if (!gamelayout->upload)
        {
            initdigimap (wolffulldigimap);
        }
    }
}

static CP_iteminfo MusicItemsWolf={CTL_X,CTL_Y,6,0,32};
static CP_itemtype MusicMenuWolf[]=
    {
        {1,"Get Them!",0},
        {1,"Searching",0},
        {1,"P.O.W.",0},
        {1,"Suspense",0},
        {1,"War March",0},
        {1,"Around The Corner!",0},

        {1,"Nazi Anthem",0},
        {1,"Lurking...",0},
        {1,"Going After Hitler",0},
        {1,"Pounding Headache",0},
        {1,"Into the Dungeons",0},
        {1,"Ultimate Conquest",0},

        {1,"Kill the S.O.B.",0},
        {1,"The Nazi Rap",0},
        {1,"Twelfth Hour",0},
        {1,"Zero Hour",0},
        {1,"Ultimate Conquest",0},
        {1,"Wolfpack",0}
    };

static CP_iteminfo MusicItemsSpear={CTL_X,CTL_Y-20,9,0,32};
static CP_itemtype MusicMenuSpear[]=
    {
        {1,"Funky Colonel Bill",0},
        {1,"Death To The Nazis",0},
        {1,"Tiptoeing Around",0},
        {1,"Is This THE END?",0},
        {1,"Evil Incarnate",0},
        {1,"Jazzin' Them Nazis",0},
        {1,"Puttin' It To The Enemy",0},
        {1,"The SS Gonna Get You",0},
        {1,"Towering Above",0}
    };

void DoJukebox(void)
{
    int which,lastsong=-1;
    unsigned start;
    static const unsigned wolfsongs[]=
        {
            GETTHEM_MUS,
            SEARCHN_MUS,
            POW_MUS,
            SUSPENSE_MUS,
            WARMARCH_MUS,
            CORNER_MUS,

            NAZI_OMI_MUS,
            PREGNANT_MUS,
            GOINGAFT_MUS,
            HEADACHE_MUS,
            DUNGEON_MUS,
            ULTIMATE_MUS,

            INTROCW3_MUS,
            NAZI_RAP_MUS,
            TWELFTH_MUS,
            ZEROHOUR_MUS,
            ULTIMATE_MUS,
            PACMAN_MUS
        };
    static const unsigned spearsongs[]=
        {
            XFUNKIE_MUS,             // 0
            XDEATH_MUS,              // 2
            XTIPTOE_MUS,             // 4
            XTHEEND_MUS,             // 7
            XEVIL_MUS,               // 17
            XJAZNAZI_MUS,            // 18
            XPUTIT_MUS,              // 21
            XGETYOU_MUS,             // 22
            XTOWER2_MUS              // 23
        };
    const unsigned *const songs = gamelayout->spear ? spearsongs : wolfsongs;
    CP_iteminfo *const items = gamelayout->spear ? &MusicItemsSpear : &MusicItemsWolf;
    CP_itemtype *const menu = gamelayout->spear ? MusicMenuSpear : MusicMenuWolf;

    IN_ClearKeysDown();
    if (!AdLibPresent && !SoundBlasterPresent)
        return;

    MenuFadeOut();

    start = (!gamelayout->spear && !gamelayout->upload) ? ((SDL_GetTicks()/10)%3)*6 : 0;

    CA_CacheGrChunk (STARTFONT+1);
    CacheLump (gamelayout->spear ? LUMP_BACKDROP : LUMP_CONTROLS);
    CA_LoadAllSounds ();

    fontnumber=1;
    ClearMScreen ();
    VWB_DrawPic(112,184,C_MOUSELBACKPIC);
    DrawStripes (10);
    SETFONTCOLOR (TEXTCOLOR,BKGDCOLOR);

    if (!gamelayout->spear)
    {
        DrawWindow (CTL_X-2,CTL_Y-6,280,13*7,BKGDCOLOR);
    }
    else
    {
        DrawWindow (CTL_X-2,CTL_Y-26,280,13*10,BKGDCOLOR);
    }

    DrawMenu (items,&menu[start]);

    SETFONTCOLOR (READHCOLOR,BKGDCOLOR);
    PrintY=15;
    WindowX = 0;
    WindowY = 320;
    US_CPrint ("Robert's Jukebox");

    SETFONTCOLOR (TEXTCOLOR,BKGDCOLOR);
    VW_UpdateScreen();
    MenuFadeIn();

    do
    {
        which = HandleMenu(items,&menu[start],NULL);
        if (which>=0)
        {
            if (lastsong >= 0)
                menu[start+lastsong].active = 1;

            StartCPMusic(songs[start + which]);
            menu[start+which].active = 2;
            DrawMenu (items,&menu[start]);
            VW_UpdateScreen();
            lastsong = which;
        }
    } while(which>=0);

    MenuFadeOut();
    IN_ClearKeysDown();
    UnCacheLump (gamelayout->spear ? LUMP_BACKDROP : LUMP_CONTROLS);
}

// M is held while the game starts. The first shareware version and the betas of Spear do not have it yet.
static bool JukeboxWanted (void)
{
    if (BURGER || PROTO || ROTT || gamelayout->spear_demo || gamelayout->sodbeta || !strcmp (gamelayout->name, "wl1a0"))
        return false;
#ifdef _WIN32
    // Windows does not tell about keys that were pressed before the window was there
    if (GetAsyncKeyState ('M') & 0x8000)
        return true;
#endif
    return Keyboard[sc_M];
}

/*
==========================
=
= InitGame
=
= Load a few things right away
=
==========================
*/

static void InitGame()
{
    boolean didjukebox=false;

    SignonScreen ();

#if defined _WIN32
    if(!fullscreen)
    {
        HWND hwndSDL = (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(window),
                                                    SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
        if(hwndSDL)
        {
            DWORD style = GetWindowLong(hwndSDL, GWL_STYLE) & ~WS_SYSMENU;
            SetWindowLong(hwndSDL, GWL_STYLE, style);
            SetWindowPos(hwndSDL, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
        }
    }
#endif
	VW_UpdateScreen();

    VH_Startup ();
    IN_Startup ();
    PM_Startup ();
    SD_Startup ();
    CA_Startup ();
    US_Startup ();

    // TODO: Will any memory checking be needed someday??


//
// build some tables
//
    InitDigiMap ();

    ReadConfig ();

    SetupSaveGames();

//
// HOLDING DOWN 'M' KEY?
//
	IN_ProcessEvents();

    if (JukeboxWanted ())
    {
        DoJukebox();
        didjukebox=true;
    }
    else

//
// draw intro screen stuff
//
    if (!BURGER && !PC98)
        IntroScreen ();

//
// load in and lock down some basic chunks
//

    CA_CacheGrChunk(STARTFONT);
    CA_CacheGrChunk(STATUSBARPIC);

    LoadLatchMem ();
    BuildTables ();          // trig tables
    SetupWalls ();

    NewViewSize (viewsize);

//
// initialize variables
//
    InitRedShifts ();
    if(!didjukebox)
    {
        FinishSignon();
        if(JukeboxWanted ())
            DoJukebox();
    }

}

//===========================================================================

/*
==========================
=
= SetViewSize
=
==========================
*/

boolean SetViewSize (unsigned width, unsigned height)
{
    viewwidth = width&~15;                  // must be divisable by 16
    viewheight = height&~1;                 // must be even
    centerx = viewwidth/2-1;
    shootdelta = ProjectionWidth()/10;
    if((unsigned) viewheight == screenHeight)
        viewscreenx = viewscreeny = screenofs = 0;
    else
    {
        viewscreenx = (screenWidth-viewwidth) / 2;
        viewscreeny = (screenHeight-StatusHeight()-viewheight)/2;
        screenofs = viewscreeny*screenWidth+viewscreenx;
    }

//
// calculate trace angles and projection constants
//
    CalcProjection (FOCALLENGTH);

    return true;
}


void ShowViewSize (int width)
{
    int oldwidth,oldheight;

    oldwidth = viewwidth;
    oldheight = viewheight;

    if(width == 21)
    {
        viewwidth = screenWidth;
        viewheight = screenHeight;
        VWB_BarScaledCoord (0, 0, screenWidth, screenHeight, 0);
    }
    else if(width == 20)
    {
        viewwidth = screenWidth;
        viewheight = screenHeight - StatusHeight();
        DrawPlayBorder ();
    }
    else
    {
        viewwidth = width*16*screenWidth/320;
        viewheight = (int) (width*16*viewratio()*screenHeight/200);
        DrawPlayBorder ();
    }

    viewwidth = oldwidth;
    viewheight = oldheight;
}


void NewViewSize (int width)
{
    viewsize = width;
    if(viewsize == 21)
        SetViewSize(screenWidth, screenHeight);
    else if(viewsize == 20)
        SetViewSize(screenWidth, screenHeight - StatusHeight());
    else
        SetViewSize(width*16*screenWidth/320, (unsigned) (width*16*viewratio()*screenHeight/200));
}



//===========================================================================

/*
==========================
=
= Quit
=
==========================
*/

static int isatty_stdout(void)
{
    return
#ifdef _WIN32
    _isatty(_fileno(stdout));
#else
    isatty(fileno(stdout)) && isatty(fileno(stderr));
#endif
}

void Quit (const char *errorStr, ...)
{
    char buffer[256];
    char *error = buffer;
    buffer[0] = 0;
    if(errorStr != NULL)
    {
        va_list vlist, vcopy;
        va_start(vlist, errorStr);
        va_copy(vcopy, vlist);
        const int length = vsnprintf(buffer, sizeof(buffer), errorStr, vcopy);
        va_end(vcopy);

        // A longer message gets a buffer of its own, if there is any memory left.
        if (length >= (int) sizeof(buffer))
        {
            char *const longer = (char *) malloc(length + 1);
            if (longer != NULL)
            {
                vsnprintf(longer, length + 1, errorStr, vlist);
                error = longer;
            }
        }
        va_end(vlist);
    }

    if (!*error)
    {
        WriteConfig ();
    }

    ShutdownId ();

    if (*error)
    {
        fputs(error, stderr);

        if (!isatty_stdout())
        {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, PROJECT_STRING,
                                     error, NULL);
        }

        VW_WaitVBL(100);
        exit(1);
    }

    exit(0);
}

//===========================================================================



/*
=====================
=
= DemoLoop
=
=====================
*/


extern int DebugOk;

static void DemoLoop()
{
    int LastDemo = 0;

    if (ROTT)
        DebugOk = 1;            // the debugging keys are always on

//
// check for launch from ted
//
    if (param_tedlevel != -1)
    {
        param_nowait = true;
        EnableEndGameMenuItem();
        NewGame(param_difficulty,0);

        if (!gamelayout->spear)
        {
            gamestate.episode = param_tedlevel/EPISODELEVELS;
            gamestate.mapon = param_tedlevel%EPISODELEVELS;
        }
        else
        {
            gamestate.episode = 0;
            gamestate.mapon = param_tedlevel;
        }
        if (!CA_LevelExists(param_tedlevel))
            Quit("This game has no level %d.", param_tedlevel);
        GameLoop();
        Quit (NULL);
    }


//
// main game cycle
//

if (!param_demotest)
{

    if ((PROTO > PROTO_MAR14 || ROTT) && !param_nowait)
        Proto_Attention ();
    if (PROTO != PROTO_MAR12)
        StartCPMusic(INTROSONG);

    if (!param_nowait && PROTO != PROTO_MAR12 && !BURGER)
        PG13 ();
    if (!param_nowait && SNESGAME)
        Snes_Intro ();

}

    while (1)
    {
        if (PROTO && !param_nowait)
            Proto_TitleLoop ();

        while (!param_nowait && BURGER)
        {
            if (Burger_Title ())
                break;
            if (SNESGAME && Snes_DemoData (0))
            {
                // Two demos with the credits between them, or one in the beta. A key opens the menu.
                Snes_PlayDemo (0);
                if (playstate == ex_abort)
                    break;
                if (Snes_DemoData (1))
                {
                    if (Snes_CreditsPage ())
                        break;
                    Snes_PlayDemo (1);
                    if (playstate == ex_abort)
                        break;
                }
                StartCPMusic (INTROSONG);
                continue;
            }
            DrawHighScores ();
            VW_UpdateScreen ();
            VW_FadeIn ();
            if (IN_UserInput (TickBase * 10))
                break;
            VW_FadeOut ();
        }

        while (!param_nowait && !PROTO && !BURGER)
        {
//
// title page
//
if (!param_demotest)
{

            if (gamelayout->sodbeta == 1)
            {
                SDL_Color pal[256];
                CA_CacheGrChunk (TITLEPALETTE);
                VL_ConvertPalette(grsegs[TITLEPALETTE], pal, 256);
                CA_CacheScreen (TITLEPIC);
                VW_UpdateScreen ();
                VL_FadeIn(0,255,pal,30);
                UNCACHEGRCHUNK (TITLEPALETTE);
            }
            else if (gamelayout->spear)
            {
                SDL_Color pal[256];
                CA_CacheGrChunk (TITLEPALETTE);
                VL_ConvertPalette(grsegs[TITLEPALETTE], pal, 256);

                CA_CacheGrChunk (TITLE1PIC);
                VWB_DrawPic (0,0,TITLE1PIC);
                UNCACHEGRCHUNK (TITLE1PIC);

                CA_CacheGrChunk (TITLE2PIC);
                VWB_DrawPic (0,80,TITLE2PIC);
                UNCACHEGRCHUNK (TITLE2PIC);
                VW_UpdateScreen ();
                VL_FadeIn(0,255,pal,30);

                UNCACHEGRCHUNK (TITLEPALETTE);
            }
            else
            {
                if (PC98)
                    Pc98_DrawPicture (JP_TITLE, 0, 0);
                else
                    CA_CacheScreen (TITLEPIC);
                VW_UpdateScreen ();
                VW_FadeIn();
            }
            if (IN_UserInput(TickBase*15))
                break;
            VW_FadeOut();
//
// credits page
//
            if (PC98)
                Pc98_DrawPicture (JP_CREDITS, 0, 0);
            else
                CA_CacheScreen (CREDITSPIC);
            VW_UpdateScreen();
            VW_FadeIn ();
            if (IN_UserInput(TickBase*10))
                break;
            VW_FadeOut ();
//
// high scores
//
            DrawHighScores ();
            VW_UpdateScreen ();
            VW_FadeIn ();

            if (IN_UserInput(TickBase*10))
                break;
}
//
// demo
//
            // They were recorded in the first mission, the original plays them in the levels of the others too
            Mission_Switch (1);
            if (!gamelayout->spear_demo)
            {
                PlayDemo (LastDemo++%4);
            }
            else
            {
                PlayDemo (LastDemo);
            }

            if (playstate == ex_abort)
                break;
            VW_FadeOut();
            if(screenHeight % 200 != 0)
                VL_ClearScreen(0);
            StartCPMusic(INTROSONG);
        }

        VW_FadeOut ();

        if (Keyboard[sc_Tab] && param_debugmode)
            RecordDemo ();
        else if (!(BURGER && startgame))        // a level was chosen on a hidden screen
            US_ControlPanel (0);

        if (startgame || loadedgame)
        {
            GameLoop ();
            if(!param_nowait)
            {
                VW_FadeOut();
                StartCPMusic(INTROSONG);
            }
        }
    }
}


//===========================================================================

static void CheckExeSuffix(char *argv[])
{
    const char *dash = strrchr(argv[0], '-');

    if (dash)
    {
        for (size_t i = 0; i < sizeof(gamenames) / sizeof(gamenames[0]); i++)
        {
            if (!strncmp(dash + 1, gamenames[i], 3))
            {
                param_game = gamenames[i];
                break;
            }
        }
    }
}

#define IFARG(str) if(!strcmp(arg, (str)))

static bool CheckParameter(int argc, char *argv[], const char *str)
{
    for (int i = 1; i < argc; i++)
    {
        char *arg = argv[i];
        IFARG(str)
        {
            return true;
        }
    }

    return false;
}

static void CheckParameters(int argc, char *argv[])
{
    bool hasError = false, showHelp = false;
    int defaultSampleRate = param_samplerate;

    for(int i = 1; i < argc; i++)
    {
        char *arg = argv[i];
        // The game version is not known yet, so accept both names.
        if (!strcmp(arg, "--goobers") || !strcmp(arg, "--debugmode"))
            param_debugmode = true;
        else IFARG("--baby")
            param_difficulty = 0;
        else IFARG("--easy")
            param_difficulty = 1;
        else IFARG("--normal")
            param_difficulty = 2;
        else IFARG("--hard")
            param_difficulty = 3;
        else IFARG("--nowait")
            param_nowait = true;
        else IFARG("--demotest")
            param_demotest = true;
        else IFARG("--tedlevel")
        {
            if(++i >= argc)
            {
                printf("The tedlevel option is missing the level argument!\n");
                hasError = true;
            }
            else param_tedlevel = atoi(argv[i]);
        }
        else IFARG("--fullscreen")
            fullscreen = true;
        else IFARG("--window")
            fullscreen = false;
        else IFARG("--nograbmouse")
            grabmouse = false;
        else IFARG("--res")
        {
            if(i + 2 >= argc)
            {
                printf("The res option needs the width and/or the height argument!\n");
                hasError = true;
            }
            else
            {
                screenWidth = atoi(argv[++i]);
                screenHeight = atoi(argv[++i]);
                unsigned factor = screenWidth / 320;
                if(screenWidth % 320 || screenHeight != 200 * factor)
                    printf("Screen size must be a multiple of 320x200!\n"), hasError = true;
                aspect = customsize = true;
            }
        }
        else IFARG("--resf")
        {
            if(i + 2 >= argc)
            {
                printf("The resf option needs the width and/or the height argument!\n");
                hasError = true;
            }
            else
            {
                screenWidth = atoi(argv[++i]);
                screenHeight = atoi(argv[++i]);
                if(screenWidth < 320)
                    printf("Screen width must be at least 320!\n"), hasError = true;
                if(screenHeight < 200)
                    printf("Screen height must be at least 200!\n"), hasError = true;
                aspect = false;
                customsize = true;
            }
        }
        else IFARG("--joystick")
        {
            if(++i >= argc)
            {
                printf("The joystick option is missing the index argument!\n");
                hasError = true;
            }
            else param_joystickindex = atoi(argv[i]);   // index is checked in InitGame
        }
        else IFARG("--samplerate")
        {
            if(++i >= argc)
            {
                printf("The samplerate option is missing the rate argument!\n");
                hasError = true;
            }
            else param_samplerate = atoi(argv[i]);
        }
        else IFARG("--audiobuffer")
        {
            if(++i >= argc)
            {
                printf("The audiobuffer option is missing the size argument!\n");
                hasError = true;
            }
            else param_audiobuffer = atoi(argv[i]);
        }
        else IFARG("--mission")
        {
            if(++i >= argc)
            {
                printf("The mission option is missing the mission argument!\n");
                hasError = true;
            }
            else
            {
                param_mission = atoi(argv[i]);
                if(param_mission < 0 || param_mission > 3)
                {
                    printf("The mission option must be between 0 and 3!\n");
                    hasError = true;
                }
                param_game = "sod";
            }
        }
        else IFARG("--game")
        {
            if(++i >= argc)
            {
                printf("The game option is missing the game argument!\n");
                hasError = true;
            }
            else
                param_game = argv[i];
        }
        else IFARG("--configdir")
        {
            if(++i >= argc)
            {
                printf("The configdir option is missing the dir argument!\n");
                hasError = true;
            }
            else
            {
                size_t len = strlen(argv[i]);
                if(len + 2 > sizeof(configdir))
                {
                    printf("The config directory is too long!\n");
                    hasError = true;
                }
                else
                {
                    strcpy(configdir, argv[i]);
                }
            }
        }
        else IFARG("--ignorenumchunks")
            param_ignorenumchunks = true;
        else IFARG("--help")
            showHelp = true;
        // Steam starts this with the arguments of DOSBox, for Spear of Destiny one is the program of the mission.
        else
        {
            const size_t length = strlen (arg);

            if (length >= 10 && !SDL_strcasecmp (arg + length - 8, "-SOD.exe")
                && SDL_toupper (arg[length - 10]) == 'M' && arg[length - 9] >= '1' && arg[length - 9] <= '3')
                startmission = arg[length - 9] - '0';
        }
        // Everything else is ignored
    }
    if(hasError || showHelp)
    {
        if(hasError) printf("\n");
        printf(
            "Started out from Intenseflow by Fabian Greffrath and Wolf4SDL by Moritz \"Ripper\" Kroll\n"
            "Original Wolfenstein 3D by id Software\n\n"
            "Usage: wolf3dport [options]\n"
            "Options:\n"
            " --help                 This help page\n"
            " --version              Print version information and exit\n"
            " --tedlevel <level>     Starts the game in the given level\n"
            " --baby                 Sets the difficulty to baby for tedlevel\n"
            " --easy                 Sets the difficulty to easy for tedlevel\n"
            " --normal               Sets the difficulty to normal for tedlevel\n"
            " --hard                 Sets the difficulty to hard for tedlevel\n"
            " --nowait               Skips intro screens\n"
            " --demotest             Skips right into the demo loop\n"
            " --fullscreen           Starts the game in fullscreen mode\n"
            " --nograbmouse          Does not grab the mouse in windowed mode\n"
            " --res <width> <height> Sets the screen resolution\n"
            "                        (must be multiple of 320x200)\n"
            " --resf <w> <h>         Sets any screen resolution >= 320x200\n"
            "                        (which may result in graphic errors)\n"
            " --joystick <index>     Use the index-th joystick if available\n"
            "                        (-1 to disable joystick, default: 0)\n"
            " --samplerate <rate>    Sets the sound sample rate (given in Hz, default: %i)\n"
            " --audiobuffer <size>   Sets the size of the audio buffer (-> sound latency)\n"
            "                        (given in bytes, default: 2048 / (44100 / samplerate))\n"
            " --ignorenumchunks      Ignores the number of chunks in VGAHEAD.*\n"
            "                        (may be useful for some broken mods)\n"
            " --configdir <dir>      Directory where config file and save games are stored\n"
#if defined(_WIN32)
            "                        (default: directory of the executable if writable)\n"
#else
            "                        (default: user data directory of SDL)\n"
#endif
            " --game <name>          Data files to use: wl6, sod, wl3, wl1 or sdm\n"
            "                        (default: the first one found, in that order)\n"
            " --mission <mission>    Mission number to play (0-3)\n"
            "                        (default: 0 -> .sod, 1-3 -> .sd*, Spear of Destiny only)\n"
            , defaultSampleRate
        );
        exit(1);
    }
}

/*
==========================
=
= main
=
==========================
*/

int main (int argc, char *argv[])
{
    printf("%s %s\n", PROJECT_NAME, PROJECT_VERSION);
    if (CheckParameter(argc, argv, "--version"))
    {
        return 0;
    }

    // Used by the installer, without a window
    if (CheckParameter(argc, argv, "--importsaves"))
        return Port_ImportSaves();
    if (CheckParameter(argc, argv, "--checkdata"))
        return Port_CheckData();
    if (argc == 4 && !strcmp(argv[1], "--findgames"))
        return Finder_Find(argv[2], argv[3]);
    if (argc == 5 && !strcmp(argv[1], "--copygame"))
        return Finder_Copy(argv[2], argv[3], argv[4]);
    if (argc == 5 && !strcmp(argv[1], "--backup"))
        return Backup_Pack(argv[2], argv[3], argv[4]);
    if (argc == 4 && !strcmp(argv[1], "--restore"))
        return Backup_Restore(argv[2], argv[3]);
    if (argc == 4 && !strcmp(argv[1], "--copymusic"))
        return Finder_CopyMusic(argv[2], argv[3]);
#ifdef DECKHELPER
    if (argc == 8 && !strcmp(argv[1], "--addgame"))
        return Steam_Add(argv[2], argv[3], argv[4], argv[5], argv[6], argv[7]);
    if (argc == 5 && !strcmp(argv[1], "--removegame"))
        return Steam_Remove(argv[2], argv[3], argv[4]);
    if (argc == 4 && !strcmp(argv[1], "--icon"))
        return Steam_Icon(argv[2], argv[3]);
    return 1;                               // it is not the game
#endif

    Port_ReadSettings();
    CheckExeSuffix(argv);
    CheckParameters(argc, argv);
    Port_ImportRequested();

#ifdef _WIN32
    ChooseGraphicsChip();
#endif
    IN_ApplyPadBackground();
    if(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, PROJECT_STRING, SDL_GetError(), NULL);
        exit(1);
    }

    // A failure is handled in SD_Startup().
    SDL_InitSubSystem(SDL_INIT_AUDIO);

    Port_SelectGame();
    if (param_game == NULL && param_mission <= 0)
    {
        VL_OpenScreen(PROJECT_NAME);
        VL_SetIcon(7);
        IN_Startup();
        US_Startup();
        Triad_Run();                        // does not come back
    }

    CheckForEpisodes();

    if (param_mission == 0 && Mission_Available(startmission))
    {
        mission = startmission;
        strcpy(extension, Mission_Extension());
    }

    InitGame();

    DemoLoop();

    Quit("Demo loop exited???");
    return 1;
}
