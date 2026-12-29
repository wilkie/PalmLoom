/*
 * SndPlaySystemSound of each of the system's sounds and of one past them:
 * the ticks it holds the program, from a tick's edge.
 */

#include "probe.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 now, before;
    UInt16 i;
    Char args[8];

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    for (i = 1; i <= 8; i++) {
        now = TimGetTicks();
        while (TimGetTicks() == now)
            ;
        before = TimGetTicks();
        SndPlaySystemSound(i);
        probeNumber(probeResult, (Int32)(TimGetTicks() - before));
        probeNumber(args, i);
        probe("SndPlaySystemSound", args, probeResult);
    }
    probeEnd();
    return 0;
}
