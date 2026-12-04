/*
 * Windows other than the display, copies between them, scrolling, saved
 * bits and bitmaps, every picture read back from the display's bits as
 * `draw` reads them.
 *
 * * `offscreen`: a window off the screen, as it is made: its fields and
 *   error. What is drawn in it is seen by copying it to the display.
 * * `modes`: one source copied onto stripes in each of the seven modes.
 * * `window`: a window on the screen at (20, 30), 60 by 40, framed: its
 *   fields, its clip, its points, and drawing in it, which is offset by
 *   its corner and clipped to it; then deleted, erasing it.
 * * `scroll`: WinScrollRectangle each way, and what it says is vacated.
 * * `save`: WinSaveBits, the display erased, WinRestoreBits elsewhere.
 * * `bitmap`: WinDrawBitmap of bitmaps made here: version 1, version 0,
 *   compressed, and one partly off the screen.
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

static Char *rect(Char *p, const RectangleType *r)
{
    p = probeNumber(p, r->topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, r->topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, r->extent.x);
    *p++ = ' ';
    return probeNumber(p, r->extent.y);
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

/* What a window's structure says of it, but where its bits are. */
static void fields(const Char *function, WinHandle handle)
{
    WindowType *w = (WindowType *)handle;
    Char *p;

    number(function, "width", w->displayWidthV20);
    number(function, "height", w->displayHeightV20);
    number(function, "its bits are the display's", w->displayAddrV20 == (void *)screen);
    number(function, "flags", *(UInt16 *)&w->windowFlags);
    rect(probeResult, &w->windowBounds);
    probe(function, "bounds", probeResult);
    p = probeNumber(probeResult, w->clippingBounds.left);
    *p++ = ' ';
    p = probeNumber(p, w->clippingBounds.top);
    *p++ = ' ';
    p = probeNumber(p, w->clippingBounds.right);
    *p++ = ' ';
    probeNumber(p, w->clippingBounds.bottom);
    probe(function, "clipping bounds", probeResult);
    number(function, "frame", w->frameType.word);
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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WinHandle display, off, win, saved;
    WindowType *w;
    RectangleType r, vacated;
    PointType point;
    UInt16 err, mode;
    Char args[24];
    Char *p;
    static const UInt8 v1[16 + 2 * 6] = {
        0, 12, 0, 6, 0, 2, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0,
        0xFF, 0xF0, 0x80, 0x10, 0xA5, 0x50, 0x80, 0x10, 0x81, 0x10, 0xFF, 0xF0};
    static const UInt8 v0[16 + 2 * 4] = {
        0, 10, 0, 4, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0xC0, 0xC0, 0x33, 0x00, 0x0C, 0x00, 0xFF, 0xC0};
    /* Twelve by five, compressed by rows: a byte of flags for each eight
     * bytes, a bit set for each that differs from the row above, and
     * those bytes. The size first, of all of it. */
    static const UInt8 packed[16 + 2 + 3 + 1 + 2 + 1 + 2] = {
        0, 12, 0, 5, 0, 2, 0x80, 0, 1, 1, 0, 0, 0, 0, 0, 0,
        0, 11,
        0xC0, 0xAA, 0xA0,
        0x00,
        0x80, 0x55,
        0x00,
        0x40, 0xF0};

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    display = WinGetDisplayWindow();
    w = (WindowType *)display;
    screen = (UInt8 *)w->displayAddrV20;
    rows = w->displayHeightV20;
    rowBytes = (Int16)((w->displayWidthV20 + 7) / 8);

    probeNote("offscreen");
    WinEraseWindow();
    err = 99;
    off = WinCreateOffscreenWindow(20, 16, screenFormat, &err);
    number("offscreen", "error", err);
    number("offscreen", "made", off != 0);
    fields("offscreen", off);
    number("offscreen", "the draw window was the display's", WinSetDrawWindow(off) == display);
    number("offscreen", "the draw window", WinGetDrawWindow() == off);
    WinGetClip(&r);
    rect(probeResult, &r);
    probe("offscreen", "its clip", probeResult);
    WinGetWindowExtent(&point.x, &point.y);
    p = probeNumber(probeResult, point.x);
    *p++ = ' ';
    probeNumber(p, point.y);
    probe("offscreen", "its extent", probeResult);
    WinEraseWindow();
    shape();
    WinDrawLine(10, 15, 40, 15);
    WinSetDrawWindow(display);
    picture("nothing on the display");
    box(&r, 0, 0, 20, 16);
    WinCopyRectangle(off, display, &r, 10, 10, winPaint);
    box(&r, 4, 4, 10, 10);
    WinCopyRectangle(off, display, &r, 40, 10, winPaint);
    box(&r, 0, 0, 20, 16);
    WinCopyRectangle(off, display, &r, 150, 150, winPaint);
    WinCopyRectangle(off, display, &r, -5, 40, winPaint);
    WinCopyRectangle(off, 0, &r, 70, 10, winPaint);
    box(&r, 0, 0, 30, 8);
    WinCopyRectangle(display, display, &r, 100, 10, winPaint);
    picture("copies");

    probeNote("modes");
    WinEraseWindow();
    for (mode = 0; mode <= 6; mode++) {
        Coord x = (Coord)(4 + mode * 22);

        stripes(x, 10, 8, 16);
        box(&r, x + 8, 10, 8, 16);
        WinDrawRectangle(&r, 0);
        box(&r, 0, 0, 16, 16);
        WinCopyRectangle(off, display, &r, x, 10, (WinDrawOperation)mode);
    }
    picture("modes");
    WinSetDrawWindow(off);
    WinGetClip(&r);
    rect(probeResult, &r);
    probe("offscreen", "its clip after swap", probeResult);
    box(&r, 0, 0, 20, 16);
    WinSetDrawWindow(display);
    WinEraseWindow();
    WinCopyRectangle(off, display, &r, 10, 10, winPaint);
    picture("the source after swap");
    WinDeleteWindow(off, false);

    probeNote("window");
    WinEraseWindow();
    box(&r, 20, 30, 60, 40);
    err = 99;
    win = WinCreateWindow(&r, simpleFrame, false, false, &err);
    number("window", "error", err);
    fields("window", win);
    picture("made");
    WinSetDrawWindow(win);
    WinDrawWindowFrame();
    picture("framed");
    WinGetClip(&r);
    rect(probeResult, &r);
    probe("window", "its clip", probeResult);
    WinGetWindowBounds(&r);
    rect(probeResult, &r);
    probe("window", "WinGetWindowBounds", probeResult);
    WinGetWindowFrameRect(win, &r);
    rect(probeResult, &r);
    probe("window", "WinGetWindowFrameRect", probeResult);
    WinGetWindowExtent(&point.x, &point.y);
    p = probeNumber(probeResult, point.x);
    *p++ = ' ';
    probeNumber(p, point.y);
    probe("window", "its extent", probeResult);
    point.x = 5;
    point.y = 7;
    WinWindowToDisplayPt(&point.x, &point.y);
    p = probeNumber(probeResult, point.x);
    *p++ = ' ';
    probeNumber(p, point.y);
    probe("window", "5 7 to the display", probeResult);
    point.x = 5;
    point.y = 7;
    WinDisplayToWindowPt(&point.x, &point.y);
    p = probeNumber(probeResult, point.x);
    *p++ = ' ';
    probeNumber(p, point.y);
    probe("window", "5 7 from the display", probeResult);
    WinDrawLine(0, 0, 59, 0);
    WinDrawLine(-10, 20, 100, 20);
    box(&r, 5, 5, 10, 10);
    WinDrawRectangle(&r, 0);
    box(&r, 50, 30, 30, 30);
    WinDrawRectangle(&r, 0);
    picture("drawn in");
    box(&r, 10, 10, 20, 20);
    WinSetClip(&r);
    WinGetClip(&r);
    rect(probeResult, &r);
    probe("window", "its clip set", probeResult);
    WinResetClip();
    WinGetClip(&r);
    rect(probeResult, &r);
    probe("window", "its clip reset", probeResult);
    WinEraseWindow();
    picture("erased");
    WinDrawLine(0, 39, 59, 39);
    WinDeleteWindow(win, true);
    number("window", "the draw window after", WinGetDrawWindow() == display);
    WinSetDrawWindow(display);
    picture("deleted");

    probeNote("scroll");
    for (mode = 0; mode <= 3; mode++) {
        static const Char *ways[] = {"up", "down", "left", "right"};

        WinEraseWindow();
        box(&r, 20, 20, 40, 30);
        WinDrawRectangleFrame(simpleFrame, &r);
        WinDrawLine(20, 20, 59, 49);
        WinDrawLine(20, 25, 59, 25);
        box(&r, 20, 20, 40, 30);
        box(&vacated, 1, 2, 3, 4);
        WinScrollRectangle(&r, (WinDirectionType)mode, 6, &vacated);
        rect(probeResult, &vacated);
        probe("vacated", ways[mode], probeResult);
        StrCopy(args, "scrolled ");
        StrCat(args, ways[mode]);
        picture(args);
    }
    WinEraseWindow();
    box(&r, 20, 20, 40, 30);
    WinDrawRectangle(&r, 0);
    box(&vacated, 1, 2, 3, 4);
    WinScrollRectangle(&r, winDown, 50, &vacated);
    rect(probeResult, &vacated);
    probe("vacated", "down past it", probeResult);
    picture("scrolled down past it");

    probeNote("save");
    WinEraseWindow();
    shape();
    box(&r, 0, 0, 20, 20);
    err = 99;
    saved = WinSaveBits(&r, &err);
    number("save", "error", err);
    number("save", "saved", saved != 0);
    WinEraseWindow();
    WinRestoreBits(saved, 30, 40);
    picture("restored");

    probeNote("bitmap");
    WinEraseWindow();
    WinDrawBitmap((BitmapPtr)v1, 10, 10);
    WinDrawBitmap((BitmapPtr)v0, 30, 10);
    WinDrawBitmap((BitmapPtr)packed, 50, 10);
    WinDrawBitmap((BitmapPtr)v1, 154, 20);
    WinDrawBitmap((BitmapPtr)v1, -4, 30);
    box(&r, 70, 8, 20, 10);
    WinDrawRectangle(&r, 0);
    WinDrawBitmap((BitmapPtr)v1, 74, 10);
    picture("bitmaps");

    WinEraseWindow();
    probeEnd();
    return 0;
}
