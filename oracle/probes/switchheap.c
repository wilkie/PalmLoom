/*
 * Where things are in the dynamic heap for a program run after another has
 * left: the probe tells where its stack, its globals and three new chunks
 * are, frees none of them, and switches to itself by SysUIAppSwitch with a
 * command of its own; run again it tells the same, and once more; the third
 * run ends it.
 */

#include "probe.h"

static UInt32 big[200];

static void tell(const Char *what, UInt16 run, UInt32 value)
{
    Char *p = probeArgs;

    while (*what)
        *p++ = *what++;
    *p++ = ' ';
    p = probeNumber(p, run);
    *p = 0;
    probeNumber(probeResult, value);
    probe("place", probeArgs, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 local = 0, card, run;
    UInt32 globals, small, handled;
    LocalID id;

    if (cmd != sysAppLaunchCmdNormalLaunch && cmd != 50001 && cmd != 50002)
        return 0;
    run = cmd == sysAppLaunchCmdNormalLaunch ? 0 : cmd - 50000;

    small = (UInt32) MemPtrNew(30);
    handled = (UInt32) MemHandleLock(MemHandleNew(700));
    globals = (UInt32) big;
    if (!probeOpen())
        return 0;
    tell("stack", run, (UInt32) &local);
    tell("globals", run, globals);
    tell("MemPtrNew", run, small);
    tell("MemHandleNew", run, handled);
    tell("the result's", run, (UInt32) probeResult);
    if (run == 2)
        probeEnd();
    SysCurAppDatabase(&card, &id);
    SysUIAppSwitch(card, id, 50001 + run, 0);
    return 0;
}
