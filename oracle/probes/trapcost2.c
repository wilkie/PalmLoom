/*
 * As trapcost, of drawing: TimGetTicks before and after many calls of
 * WinDrawChars and WinEraseRectangle, at sizes enough to tell a
 * call's own cost from a byte's, a character's or a row's, as cpuspeed
 * times loops of known clocks. The loop's own clocks are the program's;
 * what is left over is the calls'.
 */

#include "probe.h"

static Char seventy[] =
    "Palm OS Palm OS Palm OS Palm OS Palm OS Palm OS Palm OS Palm OS Palm O";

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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int32 i;
    RectangleType r;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    start();
    for (i = 0; i < 5000L; i++)
        WinDrawChars(seventy, 1, 10, 20);
    report("WinDrawChars of 1, 5,000");
    start();
    for (i = 0; i < 2000L; i++)
        WinDrawChars(seventy, 7, 10, 20);
    report("WinDrawChars of 7, 2,000");
    start();
    for (i = 0; i < 500L; i++)
        WinDrawChars(seventy, 28, 10, 20);
    report("WinDrawChars of 28, 500");

    r.topLeft.x = 10;
    r.topLeft.y = 40;
    r.extent.x = 40;
    r.extent.y = 20;
    start();
    for (i = 0; i < 2000L; i++)
        WinEraseRectangle(&r, 0);
    report("WinEraseRectangle of 40 by 20, 2,000");
    r.extent.y = 80;
    start();
    for (i = 0; i < 2000L; i++)
        WinEraseRectangle(&r, 0);
    report("WinEraseRectangle of 40 by 80, 2,000");
    r.topLeft.x = 0;
    r.extent.x = 160;
    r.extent.y = 20;
    start();
    for (i = 0; i < 2000L; i++)
        WinEraseRectangle(&r, 0);
    report("WinEraseRectangle of 160 by 20, 2,000");
    probeEnd();
    return 0;
}
