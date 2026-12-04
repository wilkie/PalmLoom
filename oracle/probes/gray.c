/*
 * Two bits a pixel: the display's modes, as ScrDisplayMode (WinScreenMode
 * from 3.5, the same trap) says them and sets them, and drawing at two
 * bits, read back from the display's bits as `draw` reads them, now two
 * bits a pixel, the first pixel the high two.
 *
 * * `mode`: what each operation answers, before and after setting two
 *   bits; the display window's fields at two bits.
 * * `drawn`: lines, rectangles, a frame, a pattern, inverting, copies to
 *   and from a window off the screen, and bitmaps of one and two bits.
 * * `back`: the mode set to its defaults, and what is then on the display.
 *
 * Text is not drawn: its pictures would be the ROM's glyphs.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"

static UInt8 *screen;
static Int16 rowBytes, rows;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void look(void)
{
    WindowType *w = (WindowType *)WinGetDisplayWindow();
    UInt32 width, height, depth;
    Boolean color;

    WinScreenMode(winScreenModeGet, &width, &height, &depth, &color);
    screen = (UInt8 *)w->displayAddrV20;
    rows = (Int16)height;
    rowBytes = (Int16)(width * depth / 8);
}

/* The picture on the display now, by its rows, as `draw` records it. */
static void picture(const Char *name)
{
    Int16 row, i, set = 0;
    Char args[48];
    Char *p;

    for (row = 0; row < rows; row++) {
        const UInt8 *bytes = screen + row * rowBytes;
        Boolean any = false;

        for (i = 0; i < rowBytes; i++)
            any |= bytes[i] != 0;
        if (!any)
            continue;
        set++;
        StrCopy(args, name);
        p = args + StrLen(args);
        *p++ = ' ';
        *p++ = (Char)('0' + row / 100);
        *p++ = (Char)('0' + row / 10 % 10);
        *p++ = (Char)('0' + row % 10);
        *p = 0;
        probeHex(probeResult, bytes, (UInt16)rowBytes);
        probe("screen", args, probeResult);
    }
    number("rows set", name, set);
}

static void mode(const Char *when, WinScreenModeOperation op, const Char *name)
{
    UInt32 width = 99, height = 99, depth = 99;
    Boolean color = 99;
    Err err;
    Char args[64];
    Char *p;

    err = WinScreenMode(op, &width, &height, &depth, &color);
    StrCopy(args, when);
    StrCat(args, " ");
    StrCat(args, name);
    p = probeNumber(probeResult, err);
    *p++ = ' ';
    p = probeNumber(p, (Int32)width);
    *p++ = ' ';
    p = probeNumber(p, (Int32)height);
    *p++ = ' ';
    p = probeNumber(p, (Int32)depth);
    *p++ = ' ';
    probeNumber(p, color);
    probe("mode", args, probeResult);
}

static void modes(const Char *when)
{
    mode(when, winScreenModeGetDefaults, "defaults");
    mode(when, winScreenModeGet, "now");
    mode(when, winScreenModeGetSupportedDepths, "depths");
    mode(when, winScreenModeGetSupportsColor, "color");
}

static void box(RectangleType *r, Coord x, Coord y, Coord w, Coord h)
{
    r->topLeft.x = x;
    r->topLeft.y = y;
    r->extent.x = w;
    r->extent.y = h;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WindowType *w;
    WinHandle off;
    RectangleType r;
    UInt32 depth;
    UInt16 err;
    Err set;
    void *before;
    static const UInt8 one[16 + 2 * 3] = {
        0, 12, 0, 3, 0, 2, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0,
        0xFF, 0xF0, 0xAA, 0xA0, 0x0F, 0x00};
    static const UInt8 two[16 + 4 * 3] = {
        0, 16, 0, 3, 0, 4, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0,
        0x00, 0x55, 0xAA, 0xFF,
        0x1B, 0x1B, 0xE4, 0xE4,
        0xFF, 0xAA, 0x55, 0x00};
    static const CustomPatternType checks = {0xF0, 0xF0, 0xF0, 0xF0, 0x0F, 0x0F, 0x0F, 0x0F};

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("mode");
    modes("at launch");
    w = (WindowType *)WinGetDisplayWindow();
    before = w->displayAddrV20;
    WinEraseWindow();
    WinDrawLine(0, 0, 20, 0);
    depth = 2;
    set = WinScreenMode(winScreenModeSet, 0, 0, &depth, 0);
    number("mode", "set to two", set);
    modes("at two");
    w = (WindowType *)WinGetDisplayWindow();
    number("window", "width", w->displayWidthV20);
    number("window", "height", w->displayHeightV20);
    number("window", "the same bits", w->displayAddrV20 == before);
    look();
    picture("just set");
    depth = 3;
    number("mode", "set to three", WinScreenMode(winScreenModeSet, 0, 0, &depth, 0));
    depth = 4;
    number("mode", "set to four", WinScreenMode(winScreenModeSet, 0, 0, &depth, 0));
    mode("after three and four", winScreenModeGet, "now");

    probeNote("drawn");
    WinEraseWindow();
    picture("erased");
    WinDrawLine(2, 2, 40, 2);
    WinDrawLine(2, 4, 30, 20);
    WinDrawGrayLine(2, 24, 40, 24);
    box(&r, 50, 2, 20, 10);
    WinDrawRectangle(&r, 0);
    box(&r, 75, 2, 20, 10);
    WinDrawRectangle(&r, 4);
    box(&r, 100, 4, 20, 10);
    WinDrawRectangleFrame(popupFrame, &r);
    box(&r, 55, 4, 8, 4);
    WinInvertRectangle(&r, 0);
    WinSetPattern((const CustomPatternType *)&checks);
    box(&r, 2, 30, 30, 12);
    WinFillRectangle(&r, 0);
    box(&r, 40, 30, 30, 12);
    WinEraseRectangle(&r, 0);
    WinDrawGrayRectangleFrame(simpleFrame, &r);
    picture("shapes");

    WinEraseWindow();
    WinDrawBitmap((BitmapPtr)one, 2, 2);
    WinDrawBitmap((BitmapPtr)two, 20, 2);
    box(&r, 40, 0, 30, 8);
    WinDrawRectangle(&r, 0);
    WinDrawBitmap((BitmapPtr)two, 44, 2);
    picture("bitmaps");

    WinEraseWindow();
    off = WinCreateOffscreenWindow(24, 8, screenFormat, &err);
    number("offscreen", "error", err);
    w = (WindowType *)off;
    number("offscreen", "width", w->displayWidthV20);
    WinSetDrawWindow(off);
    WinEraseWindow();
    WinDrawBitmap((BitmapPtr)two, 0, 0);
    WinDrawLine(0, 6, 23, 6);
    WinSetDrawWindow(WinGetDisplayWindow());
    box(&r, 0, 0, 24, 8);
    WinCopyRectangle(off, 0, &r, 10, 10, winPaint);
    WinCopyRectangle(off, 0, &r, 40, 10, winInvert);
    box(&r, 70, 10, 24, 8);
    WinDrawRectangle(&r, 0);
    box(&r, 0, 0, 24, 8);
    WinCopyRectangle(off, 0, &r, 70, 10, winMask);
    WinCopyRectangle(off, 0, &r, 100, 10, winPaintInverse);
    WinDeleteWindow(off, false);
    picture("copies");

    probeNote("back");
    WinEraseWindow();
    WinDrawLine(0, 0, 20, 0);
    WinDrawBitmap((BitmapPtr)two, 30, 0);
    number("mode", "set to defaults", WinScreenMode(winScreenModeSetToDefaults, 0, 0, 0, 0));
    modes("back");
    look();
    picture("back at one");

    WinEraseWindow();
    probeEnd();
    return 0;
}
