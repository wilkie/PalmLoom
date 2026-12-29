/*
 * Drawing across depths, and what else windows are left with:
 *
 * * `colours`: at two bits and at one, with colours WinSetColors set, a
 *   pattern filled, a gray line, a gray frame, a line inverted and a
 *   rectangle inverted; gray lines and a gray frame over black.
 * * `bitmap`: a bitmap of two bits drawn at one, at three columns.
 * * `up`: a window of one bit off the screen copied to the display at two
 *   bits in each mode, over white and over black, at two columns, and with
 *   colours set.
 * * `down`: one of two bits copied to the display at one bit, alike.
 * * `bounds`: a window off the screen given other bounds: what it says of
 *   itself, what is drawn in it, and what a copy of it takes.
 * * `initialized`: WinInitializeWindow of one off the screen, and where
 *   drawing in it goes then.
 *
 * The rows recorded are the probe's own drawing: no text.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"

typedef struct { UInt8 index, r, g, b; } Colour;

void TrapA304(const Colour *newFore, Colour *oldFore, const Colour *newBack, Colour *oldBack) SYS_TRAP(0xA304);

static const Colour black = {0, 0, 0, 0}, white = {0, 0xFF, 0xFF, 0xFF};
static const Colour dark = {0, 0x55, 0x55, 0x55}, light = {0, 0xAA, 0xAA, 0xAA};

/* Two bits, 16 by 3: each gray in runs, and mixed. */
static const UInt8 two[16 + 4 * 3] = {
    0, 16, 0, 3, 0, 4, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0,
    0x00, 0x55, 0xAA, 0xFF,
    0x1B, 0x1B, 0xE4, 0xE4,
    0xFF, 0xAA, 0x55, 0x00};
/* One bit, 16 by 3. */
static const UInt8 one[16 + 2 * 3] = {
    0, 16, 0, 3, 0, 2, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0,
    0xFF, 0x00, 0xAA, 0xCC, 0x0F, 0x35};

static UInt32 depthNow;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void depthSet(UInt32 depth)
{
    depthNow = depth;
    WinScreenMode(winScreenModeSet, 0, 0, &depth, 0);
}

static void box(RectangleType *r, Coord x, Coord y, Coord w, Coord h)
{
    r->topLeft.x = x;
    r->topLeft.y = y;
    r->extent.x = w;
    r->extent.y = h;
}

/* The first n rows of the display, 48 pixels of each. */
static void rows(const Char *name, Int16 n)
{
    const UInt8 *screen = (const UInt8 *)((WindowType *)WinGetDisplayWindow())->displayAddrV20;
    Int16 y;
    Char args[48];

    for (y = 0; y < n; y++) {
        StrCopy(args, name);
        StrCat(args, depthNow == 2 ? " at two " : " at one ");
        StrIToA(args + StrLen(args), y);
        probeHex(probeResult, screen + y * 20 * depthNow, (UInt16)(6 * depthNow));
        probe("row", args, probeResult);
    }
}

static void coloured(const Char *name, const Colour *fore, const Colour *back)
{
    static const CustomPatternType checks = {0xF0, 0xF0, 0xF0, 0xF0, 0x0F, 0x0F, 0x0F, 0x0F};
    RectangleType r;

    WinEraseWindow();
    TrapA304(fore, 0, back, 0);
    WinSetPattern((const CustomPatternType *)&checks);
    box(&r, 0, 0, 16, 6);
    WinFillRectangle(&r, 0);
    WinDrawGrayLine(18, 0, 30, 0);
    WinFillLine(18, 2, 30, 2);
    box(&r, 34, 1, 8, 4);
    WinDrawGrayRectangleFrame(simpleFrame, &r);
    WinInvertLine(0, 7, 30, 7);
    WinDrawLine(0, 8, 20, 8);
    box(&r, 0, 8, 30, 1);
    WinInvertRectangle(&r, 0);
    TrapA304(&black, 0, &white, 0);
    rows(name, 9);
}

/* A gray frame, a gray line and a filled one over black. */
static void overBlack(void)
{
    RectangleType r;

    box(&r, 0, 0, 48, 9);
    WinDrawRectangle(&r, 0);
    box(&r, 2, 1, 8, 4);
    WinDrawGrayRectangleFrame(simpleFrame, &r);
    WinDrawGrayLine(18, 0, 30, 0);
    WinFillLine(18, 2, 30, 2);
    WinDrawGrayLine(35, 0, 35, 7);
    rows("over black", 8);
}

static void copies(const Char *name, WinHandle off, Coord x)
{
    static const WinDrawOperation modes[6] = {
        winPaint, winErase, winMask, winInvert, winOverlay, winPaintInverse};
    static const Char *const names[6] = {"paint", "erase", "mask", "invert", "overlay", "inverse"};
    RectangleType r;
    Int16 i;
    Char args[48];

    for (i = 0; i < 6; i++) {
        WinEraseWindow();
        box(&r, 24, 0, 24, 3);
        WinDrawRectangle(&r, 0);
        box(&r, 0, 0, 16, 3);
        WinCopyRectangle(off, 0, &r, x, 0, modes[i]);
        WinCopyRectangle(off, 0, &r, (Coord)(x + 27), 0, modes[i]);
        StrCopy(args, name);
        StrCat(args, " ");
        StrCat(args, names[i]);
        rows(args, 3);
    }
}

static WinHandle offscreen(const UInt8 *bitmap)
{
    UInt16 err;
    WinHandle off = WinCreateOffscreenWindow(24, 8, screenFormat, &err);
    WinHandle was = WinSetDrawWindow(off);

    WinEraseWindow();
    WinDrawBitmap((BitmapPtr)bitmap, 0, 0);
    WinSetDrawWindow(was);
    return off;
}

static void across(const Char *name, WinHandle off)
{
    Char args[32];

    copies(name, off, 0);
    StrCopy(args, name);
    StrCat(args, " 3");
    copies(args, off, 3);
    TrapA304(&dark, 0, &light, 0);
    StrCopy(args, name);
    StrCat(args, " coloured");
    copies(args, off, 0);
    TrapA304(&black, 0, &white, 0);
}

static void told(const Char *when, WinHandle off)
{
    WinHandle was = WinSetDrawWindow(off);
    RectangleType r;
    Coord x, y;

    WinGetWindowExtent(&x, &y);
    number("WinGetWindowExtent x", when, x);
    number("WinGetWindowExtent y", when, y);
    WinGetWindowBounds(&r);
    probeHex(probeResult, (const UInt8 *)&r, 8);
    probe("WinGetWindowBounds", when, probeResult);
    WinGetClip(&r);
    probeHex(probeResult, (const UInt8 *)&r, 8);
    probe("WinGetClip", when, probeResult);
    x = 1;
    y = 1;
    WinWindowToDisplayPt(&x, &y);
    number("WinWindowToDisplayPt x", when, x);
    number("WinWindowToDisplayPt y", when, y);
    probeHex(probeResult, (const UInt8 *)off, 26);
    /* Where its bits are is not the matter. */
    MemSet(probeResult + 8, 8, '.');
    probe("window", when, probeResult);
    WinSetDrawWindow(was);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WinHandle off, of1, of2;
    RectangleType r;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("colours");
    depthSet(2);
    of2 = offscreen(two);
    coloured("dark on light", &dark, &light);
    coloured("white on black", &white, &black);
    overBlack();
    depthSet(1);
    of1 = offscreen(one);
    coloured("dark on light", &dark, &light);
    coloured("white on black", &white, &black);
    overBlack();

    probeNote("bitmap");
    WinEraseWindow();
    WinDrawBitmap((BitmapPtr)two, 0, 0);
    WinDrawBitmap((BitmapPtr)two, 19, 0);
    WinDrawBitmap((BitmapPtr)two, 40, 0);
    rows("bitmap", 3);

    probeNote("down");
    across("down", of2);
    probeNote("up");
    depthSet(2);
    across("up", of1);
    depthSet(1);

    probeNote("bounds");
    off = offscreen(one);
    told("made", off);
    box(&r, 5, 1, 12, 4);
    WinSetWindowBounds(off, &r);
    told("bounds set", off);
    WinSetDrawWindow(off);
    WinDrawLine(0, 1, 23, 1);
    WinResetClip();
    WinDrawLine(0, 2, 23, 2);
    WinSetDrawWindow(WinGetDisplayWindow());
    told("clip reset", off);
    box(&r, 0, 0, 24, 8);
    WinEraseWindow();
    WinCopyRectangle(off, 0, &r, 0, 0, winPaint);
    rows("bounds", 8);

    probeNote("initialized");
    WinEraseWindow();
    WinInitializeWindow(off);
    told("initialized", off);
    WinSetDrawWindow(off);
    WinDrawLine(0, 1, 23, 1);
    WinSetDrawWindow(WinGetDisplayWindow());
    rows("initialized", 6);

    WinEraseWindow();
    probeEnd();
    return 0;
}
