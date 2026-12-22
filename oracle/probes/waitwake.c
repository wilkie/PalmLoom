/*
 * Where in the tick a program goes on after it waits: EvtGetEvent with
 * timeouts of 1 to 12 ticks and nothing to give, and SysTaskDelay of 1 to
 * 12, each begun at a tick's edge; the ticks the wait took, and how many
 * times TimGetTicks is called after it before the tick turns, which says
 * how far into the tick the program went on.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void edge(void)
{
    UInt32 before = TimGetTicks();

    while (TimGetTicks() == before)
        ;
}

static void after(const Char *kind, Int32 n, UInt32 began)
{
    UInt32 now = TimGetTicks();
    Int32 spins = 0;
    Char name[24];

    while (TimGetTicks() == now)
        spins++;
    StrPrintF(name, "%s %ld", kind, n);
    number("ticks", name, (Int32)(now - began));
    number("polls to the tick", name, spins);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType event;
    Int32 n;
    UInt32 began;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    edge();
    for (n = 1; n <= 12; n++) {
        edge();
        began = TimGetTicks();
        EvtGetEvent(&event, n);
        after("EvtGetEvent", n, began);
    }
    for (n = 1; n <= 12; n++) {
        edge();
        began = TimGetTicks();
        SysTaskDelay(n);
        after("SysTaskDelay", n, began);
    }

    probeEnd();
    return 0;
}
