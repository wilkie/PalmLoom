/*
 * The emulator's battery and the pen: SysBatteryInfo's percent at ticks
 * 40, 200, 400, 800, 1300, 1800, 2200 and 2700 after the probe starts,
 * taking events five ticks apart between, the pen put down 300 and 700
 * milliseconds after the start and 15 seconds after, each for 200. The
 * emulator has no battery: a read of it is answered with what the pen's
 * last reading left. By every fifth tick, the reads are at ticks 55, 591
 * and 1091, then 2021 and 2521: the first just after the pen is first
 * lifted, each after 501 ticks after it is lifted, or 500 after the last;
 * 19 percent after the pen, full after a read with no pen since. Each
 * read asked for here is between two of those.
 */

#include "probe.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Int16 at[] = { 40, 200, 400, 800, 1300, 1800, 2200, 2700 };
    UInt32 start;
    EventType e;
    Char args[8];
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    probe("pen", "tap 80 80 after 300", "200");
    probe("pen", "tap 80 80 after 700", "200");
    probe("pen", "tap 80 80 after 15000", "200");
    start = TimGetTicks();
    for (i = 0; i < sizeof at / sizeof at[0]; i++) {
        UInt8 percent = 0xEE;

        while (TimGetTicks() < start + at[i])
            EvtGetEvent(&e, 5);
        SysBatteryInfo(false, 0, 0, 0, 0, 0, &percent);
        probeNumber(args, at[i]);
        probeNumber(probeResult, percent);
        probe("percent", args, probeResult);
    }
    probeEnd();
    return 0;
}
