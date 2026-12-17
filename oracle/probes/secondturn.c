/*
 * The ticks at which TimGetSeconds turns: the clock and the ticks read in
 * turn until the seconds have changed three times, and the tick each
 * change is first seen at.
 */

#include "probe.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 last, now;
    Int16 turns = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    last = TimGetSeconds();
    probeNumber(probeResult, (Int32)TimGetTicks());
    probe("ticks", "first", probeResult);
    while (turns < 3) {
        now = TimGetSeconds();
        if (now != last) {
            probeNumber(probeResult, (Int32)TimGetTicks());
            probe("ticks", turns == 0 ? "turned" : turns == 1 ? "turned again" : "turned a third time", probeResult);
            last = now;
            turns++;
        }
    }
    probeEnd();
    return 0;
}
