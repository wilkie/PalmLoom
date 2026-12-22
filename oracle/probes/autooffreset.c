/*
 * EvtResetAutoOffTimer, as PocketChess calls it: what it answers, the
 * first time and again, and what 2,000 calls cost in the processor's
 * time, as trapcost times calls.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int32 i;
    UInt32 before;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    number("EvtResetAutoOffTimer", "first", EvtResetAutoOffTimer());
    number("EvtResetAutoOffTimer", "again", EvtResetAutoOffTimer());
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
    for (i = 0; i < 2000; i++)
        EvtResetAutoOffTimer();
    number("ticks", "EvtResetAutoOffTimer, 2,000", (Int32)(TimGetTicks() - before));

    probeEnd();
    return 0;
}
