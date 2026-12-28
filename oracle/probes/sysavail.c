/*
 * EvtSysEventAvail as the pen goes down and up: a tap on the display asked
 * for, held 0.4 s, and the call made, pen ups ignored and not, before it,
 * while it is held, after it is lifted, and after each event taken of it
 * till a nil event; the same of a stroke in the writing area, and of a tap
 * on the silkscreen; of a tap taken while it is held; and with a key queued.
 */

#include "probe.h"

static void available(const Char *name, const Char *when)
{
    Char args[40];

    StrCopy(args, name);
    StrCat(args, " ");
    StrCat(args, when);
    probeNumber(probeResult, EvtSysEventAvail(true));
    StrCat(probeResult, EvtSysEventAvail(false) ? " 1" : " 0");
    probe("ignoring, not", args, probeResult);
}

static void until(UInt32 ticks)
{
    while (TimGetTicks() < ticks)
        ;
}

static void pen(const Char *name, const Char *args, const Char *held)
{
    UInt32 from = TimGetTicks();
    EventType e;
    Int16 i;
    Char when[16];

    probe("pen", args, held);
    until(from + 30);
    available(name, "before");
    until(from + 75);
    available(name, "held");
    until(from + 160);
    available(name, "lifted");
    for (i = 0; i < 6; i++) {
        EvtGetEvent(&e, 0);
        StrCopy(when, "took ");
        probeNumber(when + 5, e.eType);
        available(name, when);
        if (e.eType == nilEvent)
            break;
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType e;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    do {
        EvtGetEvent(&e, 0);
    } while (e.eType != nilEvent);
    pen("display", "tap 80 80 after 500", "400");
    pen("stroke", "stroke 50,172 50,208 after 500", "400");
    pen("silkscreen", "tap 146 206 after 500", "400");
    {
        UInt32 from = TimGetTicks();

        probe("pen", "tap 80 80 after 500", "1500");
        until(from + 75);
        EvtGetEvent(&e, 0);
        available("holding", e.eType == penDownEvent ? "took down" : "took other");
        until(from + 100);
        available("holding", "still");
        until(from + 250);
        available("holding", "lifted");
        do {
            EvtGetEvent(&e, 0);
        } while (e.eType != nilEvent);
        available("holding", "done");
    }
    EvtFlushKeyQueue();
    available("key", "none");
    EvtEnqueueKey('a', 0, 0);
    available("key", "queued");
    probeEnd();
    return 0;
}
