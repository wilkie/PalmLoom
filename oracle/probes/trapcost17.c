/*
 * As trapcost, of TimSetSeconds: the system tells each program the time
 * has changed, launching it, the probe too, which returns at once.
 * TimSetSeconds of the time it is, 10 times; of a day later and back, 10
 * times each.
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
    UInt32 now;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    start();
    for (i = 0; i < 10; i++)
        TimSetSeconds(TimGetSeconds());
    report("TimSetSeconds of the time it is, 10");

    now = TimGetSeconds();
    start();
    for (i = 0; i < 10; i++) {
        TimSetSeconds(now + 86400UL);
        TimSetSeconds(now);
    }
    report("TimSetSeconds of a day later and back, 10 each");

    probeEnd();
    return 0;
}
