/*
 * Drawing on the display: lines, rectangles, frames, patterns and the
 * clip, each picture read back from the display's own memory.
 *
 * A picture is recorded a row at a time: `screen` with the picture's name
 * and the row, the row's bytes in hex, a bit a pixel and the first pixel
 * the high bit. Only rows with a pixel set are recorded, and how many
 * there are, so a blank screen is recorded too.
 *
 * * `window`: what the display window's structure holds: its size, its
 *   flags, its bounds, its clip, its frame. Its address is not recorded.
 * * `frames`: WinGetFramesRectangle of each standard frame.
 * * `lines`, `gray`, `rectangles`, `frames drawn`, `patterns`, `clip`:
 *   pictures.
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

/* The picture on the display now, by its rows. */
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

static void box(RectangleType *r, Coord x, Coord y, Coord w, Coord h)
{
    r->topLeft.x = x;
    r->topLeft.y = y;
    r->extent.x = w;
    r->extent.y = h;
}

static void framed(const Char *args, FrameType frame)
{
    RectangleType r, out;

    box(&r, 20, 30, 40, 20);
    WinGetFramesRectangle(frame, &r, &out);
    rect(probeResult, &out);
    probe("frames rectangle", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WinHandle display;
    WindowType *w;
    RectangleType r;
    Coord x, y;
    CustomPatternType pattern, was;
    static const CustomPatternType stripes = {0x88, 0x44, 0x22, 0x11, 0x88, 0x44, 0x22, 0x11};
    Char *p;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    display = WinGetDisplayWindow();
    w = (WindowType *)display;
    screen = (UInt8 *)w->displayAddrV20;
    rows = w->displayHeightV20;
    rowBytes = (Int16)((w->displayWidthV20 + 7) / 8);

    probeNote("window");
    number("window", "width", w->displayWidthV20);
    number("window", "height", w->displayHeightV20);
    number("window", "has an address", screen != 0);
    number("window", "flags", *(UInt16 *)&w->windowFlags);
    rect(probeResult, &w->windowBounds);
    probe("window", "bounds", probeResult);
    p = probeNumber(probeResult, w->clippingBounds.left);
    *p++ = ' ';
    p = probeNumber(p, w->clippingBounds.top);
    *p++ = ' ';
    p = probeNumber(p, w->clippingBounds.right);
    *p++ = ' ';
    probeNumber(p, w->clippingBounds.bottom);
    probe("window", "clipping bounds", probeResult);
    number("window", "frame", w->frameType.word);
    WinGetDisplayExtent(&x, &y);
    p = probeNumber(probeResult, x);
    *p++ = ' ';
    probeNumber(p, y);
    probe("window", "display extent", probeResult);
    WinGetWindowExtent(&x, &y);
    p = probeNumber(probeResult, x);
    *p++ = ' ';
    probeNumber(p, y);
    probe("window", "window extent", probeResult);
    WinGetWindowBounds(&r);
    rect(probeResult, &r);
    probe("window", "WinGetWindowBounds", probeResult);
    WinGetPattern(&was);
    probeHex(probeResult, was, 8);
    probe("window", "the pattern at launch", probeResult);

    probeNote("frames");
    framed("none", noFrame);
    framed("simple", simpleFrame);
    framed("round", roundFrame);
    framed("bold round", boldRoundFrame);
    framed("popup", popupFrame);
    framed("dialog", dialogFrame);

    probeNote("lines");
    WinEraseWindow();
    picture("erased");
    WinDrawLine(10, 2, 50, 2);
    WinDrawLine(2, 10, 2, 40);
    WinDrawLine(10, 10, 50, 25);
    WinDrawLine(60, 10, 70, 50);
    WinDrawLine(100, 50, 90, 10);
    WinDrawLine(50, 60, 10, 45);
    WinDrawLine(5, 55, 5, 55);
    WinDrawLine(150, 100, 175, 110);
    WinDrawLine(-10, 70, 10, 90);
    WinDrawLine(120, 10, 140, 30);
    picture("lines");

    probeNote("gray");
    WinEraseWindow();
    WinDrawGrayLine(10, 2, 50, 2);
    WinDrawGrayLine(11, 4, 51, 4);
    WinDrawGrayLine(2, 10, 2, 30);
    WinDrawGrayLine(10, 10, 40, 25);
    box(&r, 60, 10, 30, 20);
    WinDrawRectangle(&r, 0);
    WinEraseLine(60, 15, 89, 15);
    WinInvertLine(55, 25, 95, 25);
    WinFillLine(10, 40, 60, 40);
    picture("gray");

    probeNote("rectangles");
    WinEraseWindow();
    box(&r, 5, 5, 30, 20);
    WinDrawRectangle(&r, 0);
    box(&r, 40, 5, 30, 20);
    WinDrawRectangle(&r, 3);
    box(&r, 80, 5, 30, 20);
    WinDrawRectangle(&r, 7);
    box(&r, 120, 5, 4, 4);
    WinDrawRectangle(&r, 7);
    box(&r, 5, 35, 40, 30);
    WinDrawRectangle(&r, 0);
    box(&r, 10, 40, 10, 10);
    WinEraseRectangle(&r, 0);
    box(&r, 25, 40, 30, 10);
    WinInvertRectangle(&r, 0);
    box(&r, 60, 35, 0, 10);
    WinDrawRectangle(&r, 0);
    box(&r, 70, 35, 10, -5);
    WinDrawRectangle(&r, 0);
    box(&r, 150, 150, 20, 20);
    WinDrawRectangle(&r, 0);
    picture("rectangles");

    probeNote("frames drawn");
    WinEraseWindow();
    box(&r, 10, 10, 30, 15);
    WinDrawRectangleFrame(simpleFrame, &r);
    box(&r, 60, 10, 30, 15);
    WinDrawRectangleFrame(roundFrame, &r);
    box(&r, 110, 10, 30, 15);
    WinDrawRectangleFrame(boldRoundFrame, &r);
    box(&r, 10, 45, 30, 15);
    WinDrawRectangleFrame(popupFrame, &r);
    box(&r, 60, 45, 30, 15);
    WinDrawRectangleFrame(dialogFrame, &r);
    box(&r, 110, 45, 30, 15);
    WinDrawGrayRectangleFrame(simpleFrame, &r);
    box(&r, 10, 80, 30, 15);
    WinDrawRectangle(&r, 0);
    box(&r, 12, 82, 26, 11);
    WinEraseRectangleFrame(simpleFrame, &r);
    box(&r, 60, 80, 2, 2);
    WinDrawRectangleFrame(roundFrame, &r);
    picture("frames drawn");

    probeNote("patterns");
    WinEraseWindow();
    for (i = 0; i < 8; i++)
        pattern[i] = stripes[i];
    WinSetPattern((const CustomPatternType *)&pattern);
    WinGetPattern(&was);
    probeHex(probeResult, was, 8);
    probe("window", "the pattern set", probeResult);
    box(&r, 3, 3, 30, 20);
    WinFillRectangle(&r, 0);
    box(&r, 40, 3, 30, 20);
    WinFillRectangle(&r, 5);
    WinFillLine(3, 30, 70, 30);
    WinFillLine(3, 33, 40, 50);
    picture("patterns");

    probeNote("clip");
    WinEraseWindow();
    box(&r, 20, 20, 50, 30);
    WinSetClip(&r);
    WinGetClip(&r);
    rect(probeResult, &r);
    probe("window", "the clip set", probeResult);
    box(&r, 0, 0, 160, 160);
    WinDrawRectangle(&r, 0);
    WinResetClip();
    WinGetClip(&r);
    rect(probeResult, &r);
    probe("window", "the clip reset", probeResult);
    WinDrawLine(0, 60, 159, 60);
    picture("clip");

    WinEraseWindow();
    probeEnd();
    return 0;
}
