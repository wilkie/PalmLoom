/*
 * As trapcost, of WinCopyRectangle 16 rows high from a window off the
 * screen of 64 by 16 to the display, at widths 8, 9, 15, 16, 17, 24, 25, 32
 * and 40: from column 0 to 0, from 3 to 3 (not shifted, a part of a byte
 * at an edge), from 0 to 3 and from 3 to 0 (shifted each way).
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

static void copies(WinHandle from, Coord width, Coord left, Coord x)
{
    RectangleType r;
    WinHandle display = WinGetDisplayWindow();
    Char name[40], *p;
    Int16 i;

    RctSetRectangle(&r, left, 0, width, 16);
    start();
    for (i = 0; i < 1000; i++)
        WinCopyRectangle(from, display, &r, x, 40, winPaint);
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    p = name;
    StrIToA(p, width);
    p += StrLen(p);
    StrCopy(p, " across, from ");
    p += StrLen(p);
    StrIToA(p, left);
    p += StrLen(p);
    StrCopy(p, " to ");
    p += StrLen(p);
    StrIToA(p, x);
    probe("ticks", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Coord widths[] = {8, 9, 15, 16, 17, 24, 25, 32, 40};
    WinHandle off;
    UInt16 error, w;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    off = WinCreateOffscreenWindow(64, 16, screenFormat, &error);
    for (w = 0; w < sizeof(widths) / sizeof(widths[0]); w++) {
        copies(off, widths[w], 0, 0);
        copies(off, widths[w], 3, 3);
        copies(off, widths[w], 0, 3);
        copies(off, widths[w], 3, 0);
    }
    WinDeleteWindow(off, false);
    probeEnd();
    return 0;
}
