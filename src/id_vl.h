// ID_VL.H

// wolf compatability

void Quit (const char *error,...);

//===========================================================================

#define CHARWIDTH		2
#define TILEWIDTH		4

//===========================================================================

extern SDL_Window *window;
extern SDL_Surface *screen, *screenBuffer, *curSurface;

extern  boolean  fullscreen;
extern  boolean  aspect; // [FG] aspect ratio correction
extern  unsigned screenWidth, screenHeight, screenPitch, bufferPitch, curPitch;
extern  unsigned scaleFactor;
extern  unsigned screenXofs;        // where the 320 columns of the original start on a wide screen
extern  unsigned screenYofs;        // and the 200 lines on the higher one of the Macintosh

extern	boolean  screenfaded;

extern SDL_Color gamepal[256];

//===========================================================================

//
// VGA hardware routines
//

#define VL_WaitVBL(a) VL_Delay((a)*8)

void VL_KeepAlive (void);           // sends the last picture again
void VL_Delay (int ms);             // waits and keeps the picture alive

extern SDL_Renderer *renderer;
void VL_CreateWindow (const char *title);
void VL_OpenScreen (const char *title);
void VL_SetIcon (int number);
void VL_ChangeResolution (int newscale);
void VL_SetResolution (int newscale);
void VL_PickSize (int newscale);
void VL_GetWindowedSize (int *width, int *height);
void VL_SetVGAPlaneMode (void);
void VL_Shutdown (void);

void VL_ConvertPalette(byte *srcpal, SDL_Color *destpal, int numColors);
void VL_FillPalette (int red, int green, int blue);
void VL_GetColor    (int color, int *red, int *green, int *blue);
void VL_SetPalette  (SDL_Color *palette, bool forceupdate);
void VL_GetPalette  (SDL_Color *palette);
void VL_FadeOut     (int start, int end, int red, int green, int blue, int steps);
void VL_FadeIn      (int start, int end, SDL_Color *palette, int steps);

byte *VL_LockSurface(SDL_Surface *surface);
void VL_UnlockSurface(SDL_Surface *surface);

byte VL_GetPixel        (int x, int y);
void VL_Plot            (int x, int y, int color);
void VL_Hlin            (unsigned x, unsigned y, unsigned width, int color);
void VL_Vlin            (int x, int y, int height, int color);
void VL_BarScaledCoord  (int scx, int scy, int scwidth, int scheight, int color);
void inline VL_Bar      (int x, int y, int width, int height, int color)
{
    // Whole lines reach to the edges of a wide screen, the first and the last one to the ones of a high screen
    if (x == 0 && width == 320)
    {
        const int top = y <= 0 ? 0 : screenYofs + scaleFactor*y;
        const int bottom = y + height >= 200 ? screenHeight : screenYofs + scaleFactor*(y + height);

        VL_BarScaledCoord(0, top, screenWidth, bottom - top, color);
    }
    else
        VL_BarScaledCoord(screenXofs + scaleFactor*x, screenYofs + scaleFactor*y,
            scaleFactor*width, scaleFactor*height, color);
}
void inline VL_ClearScreen(int color)
{
    SDL_FillSurfaceRect(curSurface, NULL, color);
}

void VL_MungePic                (byte *source, unsigned width, unsigned height);
void VL_MemToLatch              (byte *source, int width, int height,
                                    SDL_Surface *destSurface, int x, int y);
void VL_ScreenToScreen          (SDL_Surface *source, SDL_Surface *dest);
void VL_MemToScreenScaledCoord  (byte *source, int width, int height, int scx, int scy);
void VL_MemToScreenScaledCoord  (byte *source, int origwidth, int origheight, int srcx, int srcy,
                                    int destx, int desty, int width, int height);

void inline VL_MemToScreen (byte *source, int width, int height, int x, int y)
{
    if (width == 320 && screenXofs)
        VL_Bar(0, y, 320, height, 0);
    VL_MemToScreenScaledCoord(source, width, height,
        screenXofs + scaleFactor*x, screenYofs + scaleFactor*y);
}


void VL_LatchToScreenScaledCoord (SDL_Surface *source, int xsrc, int ysrc,
    int width, int height, int scxdest, int scydest);

void inline VL_LatchToScreen (SDL_Surface *source, int xsrc, int ysrc,
    int width, int height, int xdest, int ydest)
{
    VL_LatchToScreenScaledCoord(source,xsrc,ysrc,width,height,
        screenXofs + scaleFactor*xdest,screenYofs + scaleFactor*ydest);
}
void inline VL_LatchToScreenScaledCoord (SDL_Surface *source, int scx, int scy)
{
    VL_LatchToScreenScaledCoord(source,0,0,source->w,source->h,scx,scy);
}
void inline VL_LatchToScreen (SDL_Surface *source, int x, int y)
{
    VL_LatchToScreenScaledCoord(source,0,0,source->w,source->h,
        screenXofs + scaleFactor*x,screenYofs + scaleFactor*y);
}
