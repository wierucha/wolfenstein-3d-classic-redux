//
// WL_MENU.H
//
// The menus are red in Wolfenstein 3D, blue in Spear of Destiny and green in its first beta
#define MENUHUE         (!gamelayout->spear ? 0x20 : gamelayout->sodbeta == 1 ? 0x60 : 0x90)
typedef struct
{
    byte bord, bord2, deactive, bkgd, stripe, read, readh, view, text, highlight, box, headline, shade[3];
} menucolors_t;
extern menucolors_t menucolors;         // of the versions in burger.h

#define MENUCOLOR(name, pc) (gamelayout->burger ? menucolors.name : (pc))
#define BORDCOLOR       MENUCOLOR(bord, MENUHUE + 9)
#define BORD2COLOR      MENUCOLOR(bord2, MENUHUE + 3)
#define DEACTIVE        MENUCOLOR(deactive, MENUHUE + 11)
#define BKGDCOLOR       MENUCOLOR(bkgd, MENUHUE + 13)
#define STRIPE          MENUCOLOR(stripe, OLDMENUS && gamelayout->spear ? 0x6c : 0x2c)

// The first beta of Spear of Destiny still has the menus of Wolfenstein 3D
#define OLDMENUS        (!gamelayout->spear || gamelayout->sodbeta == 1)
#define HASPIC(pic)     (gamelayout->gfxmap[pic] != -1)

#define MenuFadeOut()   (gamelayout->burger ? VL_FadeOut(0,255,0,0,0,10) : !gamelayout->spear ? VL_FadeOut(0,255,43,0,0,10) : OLDMENUS ? VL_FadeOut(0,255,0,43,0,10) : VL_FadeOut(0,255,0,0,51,10))

#define READCOLOR       MENUCOLOR(read, 0x4a)
#define READHCOLOR      MENUCOLOR(readh, 0x47)
#define VIEWCOLOR       MENUCOLOR(view, 0x7f)
#define TEXTCOLOR       MENUCOLOR(text, 0x17)
#define BOXCOLOR        MENUCOLOR(box, 0x17)          // of messages
#define HIGHLIGHT       MENUCOLOR(highlight, 0x13)
#define MenuFadeIn()    VL_FadeIn(0,255,gamepal,10)


#define MENUSONG        WONDERIN_MUS

#define INTROSONG       (gamelayout->spear ? XTOWER2_MUS : NAZI_NOR_MUS)

#define SENSITIVE       60
#define CENTERX         ((int) screenWidth / 2)
#define CENTERY         ((int) screenHeight / 2)

#define MENU_X  76
#define MENU_Y  55
#define MENU_W  178
#define MENU_H  13*10+6

#define SM_X    48
#define SM_W    250

#define SM_Y1   20
#define SM_H1   4*13-7
#define SM_Y2   SM_Y1+5*13
#define SM_H2   4*13-7
#define SM_Y3   SM_Y2+5*13
#define SM_H3   3*13-7

#define CTL_X   24
#define CTL_Y   75
#define CTL_W   284
#define CTL_H   (60+4*13) // [FG] toggle always run
#define CTLM_Y  (CTL_Y - 13)            // the control menu has nine lines

#define LSM_X   85
#define LSM_Y   55
#define LSM_W   175
#define LSM_H   10*13+10

#define NM_X    50
#define NM_Y    100
#define NM_W    225
#define NM_H    13*4+15

#define NE_X    10
#define NE_Y    23
#define NE_W    320-NE_X*2
#define NE_H    200-NE_Y*2

#define CST_X           20
#define CST_Y           48
#define CST_START       60
#define CST_SPC 60


//
// TYPEDEFS
//
typedef struct {
                short x,y,amount,curpos,indent;
                } CP_iteminfo;

typedef struct {
                short active;
                char string[36];
                int (* routine)(int temp1);
                } CP_itemtype;

typedef struct {
                short allowed[4];
                } CustomCtrls;

extern CP_itemtype MainMenu[];
extern CP_iteminfo MainItems;
void ResetScoresMenuItem (void);

//
// FUNCTION PROTOTYPES
//

void US_ControlPanel(ScanCode);

void EnableEndGameMenuItem();

void SetupControlPanel(void);
void SetupSaveGames();
void CleanupControlPanel(void);

void DrawMenu(CP_iteminfo *item_i,CP_itemtype *items);
int  HandleMenu(CP_iteminfo *item_i,
                CP_itemtype *items,
                void (*routine)(int w));
void ClearMScreen(void);
void DrawWindow(int x,int y,int w,int h,int wcolor);
void DrawOutline(int x,int y,int w,int h,int color1,int color2);
void WaitKeyUp(void);
void ReadAnyControl(ControlInfo *ci);
void TicDelay(int count);
void CacheLump(int lump);
void UnCacheLump(int lump);
int StartCPMusic(int song);
int  Confirm(const char *string);
void Message(const char *string);
void CheckPause(void);
void ShootSnd(void);
void BossKey(void);

void DrawGun(CP_iteminfo *item_i,CP_itemtype *items,int x,int *y,int which,int basey,void (*routine)(int w));
void DrawHalfStep(int x,int y);
void EraseGun(CP_iteminfo *item_i,CP_itemtype *items,int x,int y,int which);
void SetTextColor(CP_itemtype *items,int hlight);
void DrawMenuGun(CP_iteminfo *iteminfo);
void DrawStripes(int y);

void DefineMouseBtns(void);
void DefineJoyBtns(void);
void DefineJoy2Btns(void); // [FG] joystick buttons 2 (Wp+, Wp-, Menu, Pause)
void DefineJoy3Btns(void); // [FG] joystick buttons 3 (StrLft, StrRgt)
void DefineKeyBtns(void);
void DefineKey2Btns(void); // [FG] keyboard buttons 2 (Wp1, Wp2, Wp3, Wp4)
void DefineKey3Btns(void); // [FG] keyboard buttons 3 (Wp+, Wp-, Menu, Pause)
void DefineKey4Btns(void); // [FG] keyboard buttons 4 (StrLft, StrRgt)
void DefineKeyMove(void);
void EnterCtrlData(int index,CustomCtrls *cust,void (*DrawRtn)(int),void (*PrintRtn)(int),int type);

void DrawMainMenu(void);
void DrawSoundMenu(void);
void DrawLoadSaveScreen(int loadsave);
void DrawNewEpisode(void);
void DrawNewGame(void);
void DrawChangeView(int view);
void DrawMouseSens(void);
void DrawCtlScreen(void);
void DrawCustomScreen(void);
void DrawCustom2Screen(void); // [FG] extended "Customize" menus
void DrawLSAction(int which);
void DrawCustMouse(int hilight);
void DrawCustJoy(int hilight);
void DrawCust2Joy(int hilight); // [FG] joystick buttons 2 (Wp+, Wp-, Menu, Pause)
void DrawCust3Joy(int hilight); // [FG] joystick buttons 3 (StrLft, StrRgt)
void DrawCustKeybd(int hilight);
void DrawCust2Keybd(int hilight); // [FG] keyboard buttons 2 (Wp1, Wp2, Wp3, Wp4)
void DrawCust3Keybd(int hilight); // [FG] keyboard buttons 3 (Wp+, Wp-, Menu, Pause)
void DrawCust4Keybd(int hilight); // [FG] keyboard buttons 4 (StrLft, StrRgt)
void DrawCustKeys(int hilight);
void PrintCustMouse(int i);
void PrintCustJoy(int i);
void PrintCust2Joy(int i); // [FG] joystick buttons 2 (Wp+, Wp-, Menu, Pause)
void PrintCust3Joy(int i); // [FG] joystick buttons 3 (StrLft, StrRgt)
void PrintCustKeybd(int i);
void PrintCust2Keybd(int i); // [FG] keyboard buttons 2 (Wp1, Wp2, Wp3, Wp4)
void PrintCust3Keybd(int i); // [FG] keyboard buttons 3 (Wp+, Wp-, Menu, Pause)
void PrintCust4Keybd(int i); // [FG] keyboard buttons 4 (StrLft, StrRgt)
void PrintCustKeys(int i);

void PrintLSEntry(int w,int color);
void TrackWhichGame(int w);
void DrawNewGameDiff(int w);
void FixupCustom(int w);
void FixupCustom2(int w); // [FG] extended "Customize" menus

int CP_NewGame(int);
int CP_Sound(int);
int  CP_LoadGame(int quick);
int  CP_SaveGame(int quick);
int CP_Control(int);
int CP_ChangeView(int);
int CP_Quit(int);
int CP_ViewScores(int);
int  CP_EndGame(int);
int  CP_CheckQuick(ScanCode scancode);
int CustomControls(int);
int Custom2Controls(int); // [FG] extended "Customize" menus
int MouseSensitivity(int);

void CheckForEpisodes(void);

void FreeMusic(void);


// [FG] extended "Customize" menus
enum {MOUSE,JOYSTICK,JOYSTICK2,JOYSTICK3,KEYBOARDBTNS,KEYBOARDMOVE,KEYBOARD2BTNS,KEYBOARD3BTNS,KEYBOARD4BTNS};        // FOR INPUT TYPES

enum menuitems
{
        newgame,
        soundmenu,
        control,
        loadgame,
        savegame,
        changeview,
        displaymenu,
        viewscores,
        backtodemo,
        quit
};

extern bool menuactive; // [FG] true if menu is active

//
// WL_INTER
//
typedef PACKED_STRUCT( {
                int kill,secret,treasure;
                int32_t time;
                }) LRstruct;

extern LRstruct LevelRatios[];

void Write (int x,int y,const char *string);
