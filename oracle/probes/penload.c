/*
 * What the digitizer's reading takes of a program's time while the pen is
 * down: a loop of the program's own, of known clocks, timed with the pen
 * up, held still in one place, and dragged.
 */

#include "probe.h"

/* 1,310,720 passes of DBRA, 10 clocks each: some 80 ticks. */
static void timed(const Char *name)
{
    UInt32 before;

    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
    asm volatile(
        "move.l #19, %%d1\n"
        "1: move.w #0xFFFF, %%d0\n"
        "2: dbra %%d0, 2b\n"
        "dbra %%d1, 1b\n"
        : : : "d0", "d1");
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

/* The pen seen down, or up. */
static void until(Boolean down)
{
    Int16 x, y;
    Boolean is;

    do
        EvtGetPen(&x, &y, &is);
    while (is != down);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    timed("pen up");
    timed("pen up again");
    probe("pen", "tap 80 80", "3000");
    until(true);
    timed("pen held");
    timed("pen held again");
    until(false);
    EvtFlushPenQueue();
    timed("pen lifted");
    probe("pen", "stroke 20,40 140,120 after 200", "2500");
    until(true);
    timed("pen dragged");
    timed("pen dragged again");
    until(false);
    EvtFlushPenQueue();
    probeEnd();
    return 0;
}
