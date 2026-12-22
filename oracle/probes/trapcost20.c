/*
 * As trapcost, of WinEraseWindow, which Klondike calls on its windows off
 * the screen before it deals: 200 times each, of a window off the screen
 * of 160 by 160, of 80 by 40, and of the display drawn in.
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

static void erase(const Char *name, WinHandle window)
{
    Int16 i;

    WinSetDrawWindow(window);
    start();
    for (i = 0; i < 200; i++)
        WinEraseWindow();
    report(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WinHandle display, big, small;
    UInt16 error;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    display = WinGetDrawWindow();
    big = WinCreateOffscreenWindow(160, 160, screenFormat, &error);
    small = WinCreateOffscreenWindow(80, 40, screenFormat, &error);
    erase("WinEraseWindow 160 by 160, 200", big);
    erase("WinEraseWindow 80 by 40, 200", small);
    erase("WinEraseWindow the display, 200", WinGetDisplayWindow());
    WinSetDrawWindow(display);
    WinDeleteWindow(big, false);
    WinDeleteWindow(small, false);

    probeEnd();
    return 0;
}
