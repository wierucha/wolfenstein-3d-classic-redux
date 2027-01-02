// WL_TEXT.C

#include "wl_def.h"
#include "padglyph.h"
#include "pc98.h"
#include <sys/stat.h>

/*
=============================================================================

TEXT FORMATTING COMMANDS
------------------------
^C<hex digit>           Change text color
^E[enter]               End of layout (all pages)
^G<y>,<x>,<pic>[enter]  Draw a graphic and push margins
^P[enter]               start new page, must be the first chars in a layout
^L<x>,<y>[ENTER]        Locate to a specific spot, x in pixels, y in lines

=============================================================================
*/

/*
=============================================================================

                                                 LOCAL CONSTANTS

=============================================================================
*/


#define BACKCOLOR       (PROTO ? 4 : 0x11)


#define WORDLIMIT       80
#define FONTHEIGHT      10
#define TOPMARGIN       (PROTO ? 10 : 16)
#define BOTTOMMARGIN    (PROTO ? 10 : 32)
#define LEFTMARGIN      (PROTO ? 10 : 16)
#define RIGHTMARGIN     (PROTO ? 10 : 16)
#define PICMARGIN       8
#define TEXTROWS        ((200-TOPMARGIN-BOTTOMMARGIN)/FONTHEIGHT)
#define SPACEWIDTH      7
#define SCREENPIXWIDTH  320
#define SCREENMID       (SCREENPIXWIDTH/2)

/*
=============================================================================

                                LOCAL VARIABLES

=============================================================================
*/

static int pagenum;
static int numpages;

static unsigned leftmargin[20];
static unsigned rightmargin[20];
static char*    text;
static unsigned rowon;

static int     picx;
static int     picy;
static int     picnum;
static int     picdelay;
static boolean layoutdone;

//===========================================================================

/*
=====================
=
= RipToEOL
=
=====================
*/

void RipToEOL (void)
{
    while (*text++ != '\n')         // scan to end of line
        ;
}


/*
=====================
=
= ParseNumber
=
=====================
*/

int ParseNumber (void)
{
    char  ch;
    char  num[80];
    char *numptr;

    //
    // scan until a number is found
    //
    ch = *text;
    while (ch < '0' || ch >'9')
        ch = *++text;

    //
    // copy the number out
    //
    numptr = num;
    do
    {
        *numptr++ = ch;
        ch = *++text;
    } while (ch >= '0' && ch <= '9');
    *numptr = 0;

    return atoi (num);
}



/*
=====================
=
= ParsePicCommand
=
= Call with text pointing just after a ^P
= Upon exit text points to the start of next line
=
=====================
*/

void ParsePicCommand (void)
{
    picy=ParseNumber();
    picx=ParseNumber();
    picnum=CA_LogicalGrChunk(ParseNumber());
    RipToEOL ();
}


void ParseTimedCommand (void)
{
    picy=ParseNumber();
    picx=ParseNumber();
    picnum=CA_LogicalGrChunk(ParseNumber());
    picdelay=ParseNumber();
    RipToEOL ();
}


/*
=====================
=
= TimedPicCommand
=
= Call with text pointing just after a ^P
= Upon exit text points to the start of next line
=
=====================
*/

void TimedPicCommand (void)
{
    ParseTimedCommand ();

    //
    // update the screen, and wait for time delay
    //
    VW_UpdateScreen ();

    //
    // wait for time
    //
    Delay(picdelay);

    //
    // draw pic
    //
    VWB_DrawPic (picx&~7,picy,picnum);
}


/*
=====================
=
= HandleCommand
=
=====================
*/

void HandleCommand (void)
{
    int     i,margin,top,bottom;
    int     picwidth,picheight,picmid;

    switch (toupper(*++text))
    {
        case 'B':
            picy=ParseNumber();
            picx=ParseNumber();
            picwidth=ParseNumber();
            picheight=ParseNumber();
            VWB_Bar(picx,picy,picwidth,picheight,BACKCOLOR);
            RipToEOL();
            break;
        case ';':               // comment
            RipToEOL();
            break;
        case 'P':               // ^P is start of next page, ^E is end of file
        case 'E':
            layoutdone = true;
            text--;             // back up to the '^'
            break;

        case 'C':               // ^c<hex digit> changes text color
            i = toupper(*++text);
            if (i>='0' && i<='9')
                fontcolor = i-'0';
            else if (i>='A' && i<='F')
                fontcolor = i-'A'+10;

            if (PROTO)
            {
                fontcolor ^= BACKCOLOR;
                text++;
                break;
            }
            fontcolor *= 16;
            i = toupper(*++text);
            if (i>='0' && i<='9')
                fontcolor += i-'0';
            else if (i>='A' && i<='F')
                fontcolor += i-'A'+10;
            text++;
            break;

        case '>':
            px = 160;
            text++;
            break;

        case 'L':
            py=ParseNumber();
            rowon = (py-TOPMARGIN)/FONTHEIGHT;
            py = TOPMARGIN+rowon*FONTHEIGHT;
            px=ParseNumber();
            while (*text++ != '\n')         // scan to end of line
                ;
            break;

        case 'T':               // ^Tyyy,xxx,ppp,ttt waits ttt tics, then draws pic
            TimedPicCommand ();
            break;

        case 'G':               // ^Gyyy,xxx,ppp draws graphic
            ParsePicCommand ();
            VWB_DrawPic (picx&~7,picy,picnum);
            picwidth = pictable[picnum-STARTPICS].width;
            picheight = pictable[picnum-STARTPICS].height;
            //
            // adjust margins
            //
            picmid = picx + picwidth/2;
            if (picmid > SCREENMID)
                margin = picx-PICMARGIN;                        // new right margin
            else
                margin = picx+picwidth+PICMARGIN;       // new left margin

            top = (picy-TOPMARGIN)/FONTHEIGHT;
            if (top<0)
                top = 0;
            bottom = (picy+picheight-TOPMARGIN)/FONTHEIGHT;
            if (bottom>=TEXTROWS)
                bottom = TEXTROWS-1;

            for (i=top;i<=bottom;i++)
                if (picmid > SCREENMID)
                    rightmargin[i] = margin;
                else
                    leftmargin[i] = margin;

            //
            // adjust this line if needed
            //
            if (px < (int) leftmargin[rowon])
                px = leftmargin[rowon];
            break;
    }
}


/*
=====================
=
= NewLine
=
=====================
*/

void NewLine (void)
{
    char    ch;

    if ((int) ++rowon == TEXTROWS)
    {
        //
        // overflowed the page, so skip until next page break
        //
        layoutdone = true;
        do
        {
            if (*text == '^')
            {
                ch = toupper(*(text+1));
                if (ch == 'E' || ch == 'P')
                {
                    layoutdone = true;
                    return;
                }
            }
            text++;
        } while (1);
    }
    px = leftmargin[rowon];
    py+= FONTHEIGHT;
}



/*
=====================
=
= HandleCtrls
=
=====================
*/

void HandleCtrls (void)
{
    char    ch;

    ch = *text++;                   // get the character and advance

    if (ch == '\n')
    {
        NewLine ();
        return;
    }
}


/*
=====================
=
= HandleWord
=
=====================
*/

void HandleWord (void)
{
    char    wword[WORDLIMIT];
    int     wordindex;
    word    wwidth,wheight,newpos;


    //
    // copy the next word into [word]
    //
    wword[0] = *text++;
    wordindex = 1;
    while (*text>32)
    {
        wword[wordindex] = *text++;
        if (++wordindex == WORDLIMIT)
            Quit ("PageLayout: Word limit exceeded");
    }
    wword[wordindex] = 0;            // stick a null at end for C

    //
    // see if it fits on this line
    //
    VW_MeasurePropString (wword,&wwidth,&wheight);

    while (px+wwidth > (int) rightmargin[rowon])
    {
        NewLine ();
        if (layoutdone)
            return;         // overflowed page
    }

    //
    // print it
    //
    newpos = px+wwidth;
    VWB_DrawPropString (wword);
    px = newpos;

    //
    // suck up any extra spaces
    //
    while (*text == ' ')
    {
        px += SPACEWIDTH;
        text++;
    }
}

// The buttons of the pad that the bottom plate was drawn for, 0 for the keyboard.
static int platestate;
static int firstpicture;               // the pages are pictures from this one on, 0 = text

static int PlateState (void)
{
    return IN_PadActive () ? 1 + IN_PadStyle () : 0;
}

// Draws the bottom line. With a pad it shows the button that exits instead of the word ESC.
static void DrawPlate (boolean shownumber)
{
    enum { ESCX = 75, ESCWIDTH = 16, ESCY = 184, ESCHEIGHT = 8, PLAINX = 72 };

    platestate = PlateState ();
    if (firstpicture)
    {
        Pc98_DrawPicture (firstpicture + pagenum - 1, 0, 0);
        shownumber = false;
    }
    else
        VWB_DrawPic (8,176,H_BOTTOMINFOPIC);

    if (platestate && !PROTO)               // the early builds have no plate
    {
        for (int y = ESCY; y < ESCY + ESCHEIGHT; y++)
            VWB_Bar (ESCX, y, ESCWIDTH, 1, VL_GetPixel (screenXofs + scaleFactor * PLAINX, screenYofs + scaleFactor * y));
        PadGlyphDraw ((byte) PAD_B[0], false, ESCX + ESCWIDTH - 10, 183);
    }

    if (shownumber)
    {
        const int oldfontcolor = fontcolor;

        snprintf(str, sizeof(str), "pg %d of %d", pagenum, numpages);
        px = 213;
        py = 183;
        fontcolor = 0x4f;                          //12^BACKCOLOR;
        if (PROTO)
        {
            px = 218;
            py = 186;
            fontcolor = 8;
        }

        VWB_DrawPropString (str);
        fontcolor = oldfontcolor;
    }
}

/*
=====================
=
= PageLayout
=
= Clears the screen, draws the pics on the page, and word wraps the text.
= Returns a pointer to the terminating command
=
=====================
*/

void PageLayout (boolean shownumber)
{
    int     i,oldfontcolor;
    char    ch;

    if (firstpicture)
    {
        pagenum++;
        DrawPlate (false);
        return;
    }

    oldfontcolor = fontcolor;

    fontcolor = PROTO ? 0x0a : 0;

    //
    // clear the screen
    //
    VWB_Bar (0,0,320,200,BACKCOLOR);
    VWB_DrawPic (0,0,H_TOPWINDOWPIC);
    VWB_DrawPic (0,8,H_LEFTWINDOWPIC);
    VWB_DrawPic (312,8,H_RIGHTWINDOWPIC);
    VWB_DrawPic (8,176,H_BOTTOMINFOPIC);


    for (i=0; i<TEXTROWS; i++)
    {
        leftmargin[i] = LEFTMARGIN;
        rightmargin[i] = SCREENPIXWIDTH-RIGHTMARGIN;
    }

    px = LEFTMARGIN;
    py = TOPMARGIN;
    rowon = 0;
    layoutdone = false;

    //
    // make sure we are starting layout text (^P first command)
    //
    while (*text <= 32)
        text++;

    if (*text != '^' || toupper(*++text) != 'P')
        Quit ("PageLayout: Text not headed with ^P");

    while (*text++ != '\n')
        ;


    //
    // process text stream
    //
    do
    {
        ch = *text;

        if (ch == '^')
            HandleCommand ();
        else
            if (ch == 9)
            {
                px = (px+8)&0xf8;
                text++;
            }
            else if (ch <= 32)
                HandleCtrls ();
            else
                HandleWord ();

    } while (!layoutdone);

    pagenum++;

    DrawPlate (shownumber);

    fontcolor = oldfontcolor;
}

//===========================================================================

/*
=====================
=
= BackPage
=
= Scans for a previous ^P
=
=====================
*/

void BackPage (void)
{
    pagenum--;
    if (firstpicture)
        return;
    do
    {
        text--;
        if (*text == '^' && toupper(*(text+1)) == 'P')
            return;
    } while (1);
}


//===========================================================================


/*
=====================
=
= CacheLayoutGraphics
=
= Scans an entire layout file (until a ^E) marking all graphics used, and
= counting pages, then caches the graphics in
=
=====================
*/
void CacheLayoutGraphics (void)
{
    char    *bombpoint, *textstart;
    char    ch;

    textstart = text;
    bombpoint = text+30000;
    numpages = pagenum = 0;

    do
    {
        if (*text == '^')
        {
            ch = toupper(*++text);
            if (ch == 'P')          // start of a page
                numpages++;
            if (ch == 'E')          // end of file, so load graphics and return
            {
                CA_CacheGrChunk(H_TOPWINDOWPIC);
                CA_CacheGrChunk(H_LEFTWINDOWPIC);
                CA_CacheGrChunk(H_RIGHTWINDOWPIC);
                CA_CacheGrChunk(H_BOTTOMINFOPIC);
                text = textstart;
                return;
            }
            if (ch == 'G')          // draw graphic command, so mark graphics
            {
                ParsePicCommand ();
                CA_CacheGrChunk (picnum);
            }
            if (ch == 'T')          // timed draw graphic command, so mark graphics
            {
                ParseTimedCommand ();
                CA_CacheGrChunk (picnum);
            }
        }
        else
            text++;

    } while (text<bombpoint);

    Quit ("CacheLayoutGraphics: No ^E to terminate file!");
}


/*
=====================
=
= ShowArticle
=
=====================
*/

void ShowArticle (char *article)
{
    unsigned    oldfontnumber = 0;
    boolean     newpage,firstpage;
    ControlInfo ci;

    text = article;
    oldfontnumber = fontnumber;
    fontnumber = 0;
    CA_CacheGrChunk(STARTFONT);
    VWB_Bar (0,0,320,200,BACKCOLOR);
    if (!firstpicture)
        CacheLayoutGraphics ();

    newpage = true;
    firstpage = true;

    do
    {
        if (newpage)
        {
            newpage = false;
            PageLayout (true);
            VW_UpdateScreen ();
            if (firstpage)
            {
                VL_FadeIn(0,255,gamepal,10);
                firstpage = false;
            }
        }
        VL_Delay(5);

        LastScan = 0;
        ReadAnyControl(&ci);
        if (platestate != PlateState ())
        {
            DrawPlate (true);
            VW_UpdateScreen ();
        }
        Direction dir = ci.dir;
        switch(dir)
        {
            case dir_North:
            case dir_South:
                break;

            default:
                if(ci.button0) dir = dir_South;
                switch(LastScan)
                {
                    case sc_UpArrow:
                    case sc_PgUp:
                    case sc_LeftArrow:
                        dir = dir_North;
                        break;

                    case sc_Enter:
                    case sc_DownArrow:
                    case sc_PgDn:
                    case sc_RightArrow:
                        dir = dir_South;
                        break;
                }
                break;
        }

        switch(dir)
        {
            case dir_North:
            case dir_West:
                if (pagenum>1)
                {
                    BackPage ();            // the text is at the end of this page
                    BackPage ();
                    newpage = true;
                }
                TicDelay(20);
                break;

            case dir_South:
            case dir_East:
                if (pagenum<numpages)
                {
                    newpage = true;
                    // show it now, a button turns one page and has to be let go first
                    if (ci.button0)
                    {
                        newpage = false;
                        PageLayout (true);
                        VW_UpdateScreen ();
                    }
                }
                while (ci.button0)
                {
                    VL_Delay(5);
                    ReadAnyControl(&ci);
                }
                TicDelay(20);
                break;

            default:
                break;
        }
    } while (LastScan != sc_Escape && !ci.button1);

    IN_ClearKeysDown ();
    fontnumber = oldfontnumber;
}


// The Japanese version has pictures instead of the texts.
void ShowPictures (int first, int count)
{
    firstpicture = first;
    pagenum = 0;
    numpages = count;
    ShowArticle (NULL);
    firstpicture = 0;
}


//===========================================================================

int     endextern = T_ENDART1;
char endfilename[16] = "ENDART1.";

/*
=================
=
= HelpScreens
=
=================
*/

// The early builds have their texts in files of their own.
static boolean ShowTextFile (const char *name)
{
    char *const path = DataFilePath (name, extension);
    memptr file;
    boolean ok = false;

    if (CA_LoadFile (path, &file))
    {
        struct stat info;
        const size_t size = stat (path, &info) ? 0 : (size_t) info.st_size;
        char *const article = (char *) calloc (1, size + 32000);        // the viewer looks far ahead

        CHECKMALLOCRESULT(article);
        memcpy (article, file, size);
        free (file);
        ShowArticle (article);
        free (article);
        ok = true;
    }
    free (path);
    return ok;
}

bool HaveHelpText (void)
{
    return PC98 || (!gamelayout->spear && !gamelayout->goodtimes && (PROTO || gamelayout->gfxmap[T_HELPART] != -1));
}

void HelpScreens (void)
{
    if (PROTO)
    {
        if (!ShowTextFile ("helpart."))
            return;
    }
    else if (PC98)
        ShowPictures (JP_HELP, JP_HELPPAGES);
    else
    {
        CA_CacheGrChunk (T_HELPART);
        ShowArticle ((char *) grsegs[T_HELPART]);
        UNCACHEGRCHUNK (T_HELPART);
    }
    MenuFadeOut ();
}

void OrderingInfo (void)
{
    if (ShowTextFile ("orderart."))
        MenuFadeOut ();
}

//
// END ARTICLES
//
void EndText (void)
{
    int     artnum;
    char    *text;

    ClearMemory ();

    if (PC98)
        ShowPictures (JP_ENDINGS + gamestate.episode % 6 * 2, 2);
    else
    {
        artnum = endextern+gamestate.episode%6;
        CA_CacheGrChunk (artnum);
        text = (char *)grsegs[artnum];

        ShowArticle (text);

        UNCACHEGRCHUNK(artnum);
    }


    VW_FadeOut();
    SETFONTCOLOR(0,15);
    IN_ClearKeysDown();

    FreeMusic ();
}
