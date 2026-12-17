/*
 * The ticks and seconds a program sees first thing, put on the device by
 * the host's installer a resource at a time (oracle/host/install.lua) and
 * launched at the edge of the tick it tells, the first record, the
 * host's. With 400 string resources more, from launchinstall3.rcp.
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
