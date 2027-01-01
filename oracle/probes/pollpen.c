/*
 * The pen tapped, held still, dragged, and in the writing area, as the
 * program asks for events with no time to wait: each event and when.
 */

#include "probe.h"

static UInt32 since;

static void __attribute__((unused)) number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* An event but for nil ones, and the fifth of a second it came in. */
static void told(const Char *args, EventType *e)
{
    Char *p = probeNumber(probeResult, e->eType);

    *p++ = ' ';
    if (e->eType == keyDownEvent) {
        p = probeNumber(p, e->data.keyDown.chr);
        *p++ = ' ';
        p = probeNumber(p, e->data.keyDown.modifiers);
    } else if (e->eType == appStopEvent) {
        StrCopy(p, "stop");
        p += 4;
    } else {
        p = probeNumber(p, e->screenX);
        *p++ = ' ';
        p = probeNumber(p, e->screenY);
    }
    StrCopy(p, " at ");
    probeNumber(p + 4, (TimGetTicks() - since + 10) / 20);
    probe("event", args, probeResult);
}

static void begin(const Char *args)
{
    EvtFlushPenQueue();
    EvtFlushKeyQueue();
    since = TimGetTicks();
    (void)args;
}

static void polled(const Char *args, UInt16 ticks, Int32 timeout, Boolean moves)
{
    EventType e;

    while (TimGetTicks() - since < ticks) {
        EvtGetEvent(&e, timeout);
        if (e.eType != nilEvent && (moves || e.eType != penMoveEvent))
            told(args, &e);
        SysHandleEvent(&e);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    begin("tap");
    probe("pen", "tap 80 80 after 1000", "200");
    polled("tap", 250, 0, false);
    begin("held");
    probe("pen", "tap 40 60 after 1100", "1500");
    polled("held", 400, 0, false);
    begin("dragged");
    probe("pen", "stroke 20,40 120,40 after 1000", "800");
    polled("dragged", 350, 0, false);
    begin("written");
    probe("pen", "stroke 30,180 30,210 after 1100", "600");
    polled("written", 350, 0, false);
    probeEnd();
    return 0;
}
