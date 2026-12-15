/*
 * WinCopyRectangle of a source rectangle that passes its window's edges:
 * past the right and the bottom, before the left and the top, and of a
 * source whose clip is smaller than it; and a strip 176 wide copied onto
 * the display, as Tank! tiles its ground. Each onto stripes, so that what
 * is not copied shows; each picture read back from the display's bits as
 * `draw` reads them.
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

static void box(RectangleType *r, Coord x, Coord y, Coord w, Coord h)
{
    r->topLeft.x = x;
    r->topLeft.y = y;
    r->extent.x = w;
    r->extent.y = h;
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

static void stripes(Coord x, Coord y, Coord w, Coord h)
{
    Coord i;

    for (i = 0; i < w; i += 2)
        WinDrawLine(x + i, y, x + i, y + h - 1);
}

/* A shape to copy: a square's edge, a diagonal and a block. */
static void shape(void)
{
    RectangleType r;

    box(&r, 0, 0, 16, 16);
    WinDrawRectangleFrame(simpleFrame, &r);
    box(&r, 1, 1, 14, 14);
    WinEraseRectangle(&r, 0);
    WinDrawLine(0, 0, 15, 15);
    box(&r, 2, 9, 5, 5);
    WinDrawRectangle(&r, 0);
}

static void copied(const Char *name, WinHandle from, Coord x, Coord y, Coord w, Coord h, Coord at, Coord down)
{
    RectangleType r;

    WinEraseWindow();
    stripes(0, 0, 160, 160);
    box(&r, x, y, w, h);
    WinCopyRectangle(from, WinGetDisplayWindow(), &r, at, down, winPaint);
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WinHandle display, off, strip;
    Err err;
    RectangleType r;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    display = WinGetDisplayWindow();
    screen = (UInt8 *)((WindowType *)display)->displayAddrV20;
    rowBytes = (Int16)(((WindowType *)display)->displayWidthV20 / 8);
    rows = ((WindowType *)display)->displayHeightV20;

    off = WinCreateOffscreenWindow(20, 16, screenFormat, &err);
    WinSetDrawWindow(off);
    WinEraseWindow();
    shape();
    WinDrawLine(0, 15, 19, 15);
    WinDrawLine(19, 0, 19, 15);
    WinSetDrawWindow(display);
    copied("whole", off, 0, 0, 20, 16, 10, 10);
    copied("past the right and the bottom", off, 0, 0, 40, 32, 10, 10);
    copied("before the left and the top", off, -6, -6, 20, 20, 40, 40);
    copied("from the middle past both", off, 10, 8, 20, 20, 80, 10);
    WinSetDrawWindow(off);
    box(&r, 4, 4, 8, 8);
    WinSetClip(&r);
    WinSetDrawWindow(display);
    copied("of a source clipped smaller", off, 0, 0, 20, 16, 10, 60);
    WinSetDrawWindow(off);
    WinResetClip();
    WinSetDrawWindow(display);

    strip = WinCreateOffscreenWindow(176, 16, screenFormat, &err);
    WinSetDrawWindow(strip);
    WinEraseWindow();
    stripes(0, 0, 176, 16);
    WinDrawLine(0, 0, 175, 15);
    WinSetDrawWindow(display);
    copied("a strip 176 wide, 176 by 176 of it", strip, 0, 0, 176, 176, 0, 20);
    box(&r, 130, 0, 30, 10);
    WinEraseWindow();
    WinDrawRectangle(&r, 0);
    box(&r, 140, 0, 40, 10);
    WinCopyRectangle(display, display, &r, 0, 100, winPaint);
    picture("the display's own, past its right");
    WinDeleteWindow(strip, false);
    WinDeleteWindow(off, false);
    probeEnd();
    return 0;
}
