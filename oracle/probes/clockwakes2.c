/*
 * When the seconds turn after the clock is set: the ticks gone between the
 * setting and each of the next three turns, set at moments a third of a
 * second apart, and the seconds then. Programs take the seconds for
 * SysRandom's seed.
 */

#include "probe.h"

static void turns(UInt16 after)
{
    static const UInt32 minute = 3160857600UL;
    UInt32 last, now, set;
    Int16 i;
    Char args[24], *p;

    now = TimGetSeconds();
    while (TimGetSeconds() == now)
        ;
    now = TimGetTicks();
    while (TimGetTicks() - now < after)
        ;
    TimSetSeconds(minute + 45);
    set = TimGetTicks();
    last = TimGetSeconds();
    StrCopy(args, "set after ");
    probeNumber(args + 10, after);
    probeNumber(probeResult, last - minute);
    probe("seconds", args, probeResult);
    for (i = 0; i < 3; i++) {
        while ((now = TimGetSeconds()) == last)
            ;
        last = now;
        p = probeNumber(probeResult, now - minute);
        StrCopy(p, " at ");
        probeNumber(p + 4, TimGetTicks() - set);
        probe("turned", args, probeResult);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    turns(10);
    turns(43);
    turns(76);
    probeEnd();
    return 0;
}
