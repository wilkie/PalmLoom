/*
 * As trapcost, of WinCopyRectangle of 16 by 16 not shifted, from column
 * 0 of windows off the screen 16, 32 and 64 across to the display at
 * rows 0 and 40, and from row 0 of one 16 by 64 and row 48 of it: what of
 * a copy's source and destination its cost follows past its size.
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

static void copies(const Char *name, WinHandle from, Coord top, Coord y)
{
    RectangleType r;
    WinHandle display = WinGetDisplayWindow();
    Int16 i;

    RctSetRectangle(&r, 0, top, 16, 16);
    start();
    for (i = 0; i < 1000; i++)
        WinCopyRectangle(from, display, &r, 0, y, winPaint);
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WinHandle w16, w32, w64, tall;
    UInt16 error;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    w16 = WinCreateOffscreenWindow(16, 16, screenFormat, &error);
    w32 = WinCreateOffscreenWindow(32, 16, screenFormat, &error);
    w64 = WinCreateOffscreenWindow(64, 16, screenFormat, &error);
    tall = WinCreateOffscreenWindow(16, 64, screenFormat, &error);
    copies("of 16 across to row 0, 1,000", w16, 0, 0);
    copies("of 16 across to row 40, 1,000", w16, 0, 40);
    copies("of 32 across to row 0, 1,000", w32, 0, 0);
    copies("of 64 across to row 0, 1,000", w64, 0, 0);
    copies("of 64 across to row 40, 1,000", w64, 0, 40);
    copies("of 16 by 64 from row 0, 1,000", tall, 0, 0);
    copies("of 16 by 64 from row 48, 1,000", tall, 48, 0);
    WinDeleteWindow(tall, false);
    WinDeleteWindow(w64, false);
    WinDeleteWindow(w32, false);
    WinDeleteWindow(w16, false);
    probeEnd();
    return 0;
}
