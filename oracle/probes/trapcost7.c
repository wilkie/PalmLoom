/*
 * As trapcost, of what a game's start-up calls to draw off the screen:
 * WinCreateOffscreenWindow of 16 and 64 square made in a run, timed, and
 * then deleted by WinDeleteWindow, timed; made and deleted in turn, 16
 * and 160 square; WinSetDrawWindow and WinGetDrawWindow; and
 * MemHandleLock with MemPtrUnlock.
 */

#include "probe.h"

static WinHandle windows[100];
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

static void run(const Char *made, const Char *deleted, Coord size, Int16 each)
{
    UInt16 error;
    Int16 i;

    start();
    for (i = 0; i < each; i++)
        windows[i] = WinCreateOffscreenWindow(size, size, screenFormat, &error);
    report(made);
    start();
    for (i = 0; i < each; i++)
        WinDeleteWindow(windows[i], false);
    report(deleted);
}

static void turns(const Char *name, Coord size, Int16 times)
{
    UInt16 error;
    Int16 i;

    start();
    for (i = 0; i < times; i++)
        WinDeleteWindow(WinCreateOffscreenWindow(size, size, screenFormat, &error), false);
    report(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WinHandle display;
    MemHandle handle;
    Int32 i;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    run("WinCreateOffscreenWindow 16 square, 100 in a run",
        "WinDeleteWindow 16 square, 100 in a run", 16, 100);
    run("WinCreateOffscreenWindow 64 square, 50 in a run",
        "WinDeleteWindow 64 square, 50 in a run", 64, 50);
    turns("made and deleted, 16 square, 200", 16, 200);
    turns("made and deleted, 160 square, 200", 160, 200);
    display = WinGetDrawWindow();
    start();
    for (i = 0; i < 5000; i++)
        WinSetDrawWindow(display);
    report("WinSetDrawWindow, 5,000");
    start();
    for (i = 0; i < 5000; i++)
        WinGetDrawWindow();
    report("WinGetDrawWindow, 5,000");
    handle = MemHandleNew(16);
    start();
    for (i = 0; i < 2000; i++)
        MemPtrUnlock(MemHandleLock(handle));
    report("MemHandleLock and MemPtrUnlock, 2,000");
    MemHandleFree(handle);
    probeEnd();
    return 0;
}
