/*
 * As trapcost, of WinCopyRectangle where trapcost13 does not reach: of the
 * display to itself onto its own source, a row lower or a word or pixels
 * to the right (the copy run backwards) and a row higher (forwards), a
 * word and part of one across and shifted each way; of a rectangle
 * reaching past a window's left and top; with no window given for the
 * source or the destination (the draw window, the display); and in the
 * other transfer modes, not shifted and shifted.
 */

#include "probe.h"

static UInt32 before;

static void start(void)
{
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
}

static void copies(const Char *name, WinHandle from, WinHandle to, Coord left, Coord top,
                   Coord width, Coord height, Coord x, Coord y, WinDrawOperation mode)
{
    RectangleType r;
    Int16 i;

    RctSetRectangle(&r, left, top, width, height);
    start();
    for (i = 0; i < 1000; i++)
        WinCopyRectangle(from, to, &r, x, y, mode);
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WinHandle off, display;
    UInt16 error;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    display = WinGetDisplayWindow();
    off = WinCreateOffscreenWindow(64, 16, screenFormat, &error);
    copies("32 by 16 a row lower", display, display, 0, 40, 32, 16, 0, 41, winPaint);
    copies("32 by 16 eight rows lower", display, display, 0, 40, 32, 16, 0, 48, winPaint);
    copies("8 by 16 a row lower", display, display, 0, 40, 8, 16, 0, 41, winPaint);
    copies("20 by 16 a row lower", display, display, 0, 40, 20, 16, 0, 41, winPaint);
    copies("32 by 16 a row lower, 3 right", display, display, 0, 40, 32, 16, 3, 41, winPaint);
    copies("32 by 16 a row lower, 3 left", display, display, 3, 40, 32, 16, 0, 41, winPaint);
    copies("8 by 16 a row lower, 3 right", display, display, 0, 40, 8, 16, 3, 41, winPaint);
    copies("32 by 16 16 right", display, display, 0, 40, 32, 16, 16, 40, winPaint);
    copies("32 by 16 3 right", display, display, 0, 40, 32, 16, 3, 40, winPaint);
    copies("32 by 16 a row higher", display, display, 0, 41, 32, 16, 0, 40, winPaint);
    copies("32 by 16 a row higher, 3 right", display, display, 0, 41, 32, 16, 3, 40, winPaint);
    copies("past the left and top", off, display, -8, -4, 32, 16, 0, 40, winPaint);
    copies("past the display's left and top", off, display, 0, 0, 32, 16, -8, -4, winPaint);
    copies("no source window", 0, off, 0, 40, 32, 16, 0, 0, winPaint);
    copies("no destination window", off, 0, 0, 0, 32, 16, 0, 40, winPaint);
    copies("erase", off, display, 0, 0, 32, 16, 0, 40, winErase);
    copies("mask", off, display, 0, 0, 32, 16, 0, 40, winMask);
    copies("invert", off, display, 0, 0, 32, 16, 0, 40, winInvert);
    copies("overlay", off, display, 0, 0, 32, 16, 0, 40, winOverlay);
    copies("paint inverse", off, display, 0, 0, 32, 16, 0, 40, winPaintInverse);
    copies("swap", off, display, 0, 0, 32, 16, 0, 40, winSwap);
    copies("erase shifted", off, display, 0, 0, 32, 16, 3, 40, winErase);
    copies("mask shifted", off, display, 0, 0, 32, 16, 3, 40, winMask);
    copies("invert shifted", off, display, 0, 0, 32, 16, 3, 40, winInvert);
    copies("overlay shifted", off, display, 0, 0, 32, 16, 3, 40, winOverlay);
    copies("paint inverse shifted", off, display, 0, 0, 32, 16, 3, 40, winPaintInverse);
    copies("swap shifted", off, display, 0, 0, 32, 16, 3, 40, winSwap);
    WinDeleteWindow(off, false);
    probeEnd();
    return 0;
}
