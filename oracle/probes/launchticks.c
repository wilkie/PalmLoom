/*
 * The ticks and seconds a program sees first thing as it is launched, as
 * a game seeds its random numbers from them: TimGetTicks and
 * TimGetSeconds before anything else, then probeOpen.
 */

#include "probe.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 ticks, seconds;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    ticks = TimGetTicks();
    seconds = TimGetSeconds();
    if (!probeOpen())
        return 0;
    probeNumber(probeResult, (Int32)ticks);
    probe("ticks", "first", probeResult);
    probeNumber(probeResult, (Int32)seconds);
    probe("seconds", "first", probeResult);
    probeEnd();
    return 0;
}
