/*
 * As trapcost, of WinCopyRectangle of 17 by 16 from a window off the
 * screen of 64 by 16 to the display, as Invaders copies its own: taken from
 * column 47 and put at columns 47, 46, 44, 42 and 40, shifted 0, 1, 3, 5
 * and 7 within the byte, and from column 40 put at 45, shifted the other
 * way.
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

static void report(const Char *name)
{
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

static void copies(const Char *name, WinHandle from, Coord left, Coord x)
{
    RectangleType r;
    WinHandle display = WinGetDisplayWindow();
    Int16 i;

    RctSetRectangle(&r, left, 0, 17, 16);
    start();
    for (i = 0; i < 1000; i++)
        WinCopyRectangle(from, display, &r, x, 40, winPaint);
    report(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WinHandle off;
    UInt16 error;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    off = WinCreateOffscreenWindow(64, 16, screenFormat, &error);
    copies("from 47 to 47, 1,000", off, 47, 47);
    copies("from 47 to 46, 1,000", off, 47, 46);
    copies("from 47 to 44, 1,000", off, 47, 44);
    copies("from 47 to 42, 1,000", off, 47, 42);
    copies("from 47 to 40, 1,000", off, 47, 40);
    copies("from 40 to 45, 1,000", off, 40, 45);
    WinDeleteWindow(off, false);
    probeEnd();
    return 0;
}
