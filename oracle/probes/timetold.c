/*
 * What a program is launched with as the clock is set: the command, its
 * block and the launch's flags, whether it has its globals, and when, by
 * TimSetSeconds to another time and to the time it is, and by
 * SysBroadcastActionCode of the same command.
 */

#include "probe.h"

static UInt16 told;
static UInt32 during;
static UInt16 flags;
static Boolean noBlock;

static void report(const Char *name)
{
    probeNumber(probeResult, told);
    probe("told", name, probeResult);
    probeNumber(probeResult, flags);
    probe("flags", name, probeResult);
    probeNumber(probeResult, noBlock);
    probe("no block", name, probeResult);
    probeNumber(probeResult, (Int32)during);
    probe("seconds seen", name, probeResult);
    told = 0;
    during = 0;
    flags = 0;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd == sysAppLaunchCmdTimeChange && (launchFlags & sysAppLaunchFlagSubCall)) {
        told++;
        flags = launchFlags;
        noBlock = !cmdPBP;
        during = TimGetSeconds() - 3000000000UL;
        return 0;
    }
    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    report("before");
    TimSetSeconds(3000000010UL);
    report("another time");
    TimSetSeconds(TimGetSeconds());
    report("the time it is");
    SysBroadcastActionCode(sysAppLaunchCmdTimeChange, 0);
    report("broadcast");
    probeEnd();
    return 0;
}
