/*
 * Where in the tick a program goes on after it waits, the pen held down:
 * EvtGetEvent with timeouts of 1 to 4 ticks, eight times over, while the
 * digitizer is read every second tick; the event each gives, the ticks it
 * took, and how many times TimGetTicks is called after it before the tick
 * turns, in fifties: some 353 where the digitizer is read as the wait ends,
 * 511 where it is not.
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
    number("fifties of polls", name, spins / 50);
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

    probe("pen", "tap 80 80 after 300", "2500");
    while (EvtGetEvent(&event, 10), event.eType != penDownEvent)
        ;
    for (n = 0; n < 32; n++) {
        edge();
        began = TimGetTicks();
        EvtGetEvent(&event, n % 4 + 1);
        after(event.eType == nilEvent ? "nil" : "event", n, began);
    }

    probeEnd();
    return 0;
}
