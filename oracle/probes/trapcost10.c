/*
 * As trapcost, of WinDrawBitmap of a bitmap of 64 by 32 drawn to the
 * display at 0 0, 8 8 and 3 8, and to a window off the screen of its size
 * at 0 0, as Invaders draws its own; and DmGetResource of the probe's own
 * code and DmReleaseResource of it, timed apart.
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

static void drawn(const Char *name, BitmapType *b, Coord x, Coord y)
{
    Int16 i;

    start();
    for (i = 0; i < 1000; i++)
        WinDrawBitmap(b, x, y);
    report(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    BitmapType *b = MemPtrNew(sizeof(BitmapType) + 8 * 32);
    MemHandle handles[200];
    WinHandle display, off;
    UInt16 error;
    Int16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    MemSet(b, sizeof(BitmapType) + 8 * 32, 0x5A);
    MemSet(b, sizeof(BitmapType), 0);
    b->width = 64;
    b->height = 32;
    b->rowBytes = 8;
    drawn("to the display at 0 0, 1,000", b, 0, 0);
    drawn("to the display at 8 8, 1,000", b, 8, 8);
    drawn("to the display at 3 8, 1,000", b, 3, 8);
    display = WinGetDrawWindow();
    off = WinCreateOffscreenWindow(64, 32, screenFormat, &error);
    WinSetDrawWindow(off);
    drawn("off the screen at 0 0, 1,000", b, 0, 0);
    drawn("off the screen at 3 0, 1,000", b, 3, 0);
    WinSetDrawWindow(display);
    WinDeleteWindow(off, false);
    MemPtrFree(b);
    start();
    for (i = 0; i < 200; i++)
        handles[i] = DmGetResource('code', 1);
    report("DmGetResource of its own code 1, 200");
    start();
    for (i = 0; i < 200; i++)
        DmReleaseResource(handles[i]);
    report("DmReleaseResource of it, 200");
    probeEnd();
    return 0;
}
