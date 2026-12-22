/*
 * As trapcost, of TimGetSeconds, which Dali Clock calls as it waits for
 * the second to turn: 40,000 times, and 40,000 of TimGetTicks for the
 * loop's own measure.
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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int32 i;
    volatile UInt32 sink = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    start();
    for (i = 0; i < 40000; i++)
        sink += TimGetSeconds();
    report("TimGetSeconds, 40,000");
    start();
    for (i = 0; i < 40000; i++)
        sink += TimGetTicks();
    report("TimGetTicks, 40,000");

    probeEnd();
    return 0;
}
