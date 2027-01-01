/*
 * The first hard button pressed again sooner and later than the double tap's
 * delay, held past it, and with the pen down between: its keys' modifiers.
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
    UInt16 first, period, twice = 60;
    Boolean ahead;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    PrefSetPreference(prefHard1CharAppCreator, 'Prob');
    begin("sooner");
    probe("button", "press 1 after 1000", "300");
    probe("button", "press 1 after 2500", "300");
    polled("sooner", 400, 10, false);
    begin("later");
    probe("button", "press 1 after 3000", "300");
    probe("button", "press 1 after 6000", "300");
    polled("later", 750, 10, false);
    begin("held");
    probe("button", "press 1 after 3000", "2600");
    polled("held", 700, 10, false);
    begin("pen between");
    probe("button", "press 1 after 3000", "300");
    probe("pen", "tap 80 80 after 3900", "200");
    probe("button", "press 1 after 4600", "300");
    polled("pen between", 600, 10, false);
    KeyRates(false, &first, &period, &twice, &ahead);
    twice = 60;
    KeyRates(true, &first, &period, &twice, &ahead);
    begin("shorter");
    probe("button", "press 1 after 3000", "300");
    probe("button", "press 1 after 4200", "300");
    polled("shorter", 600, 10, false);
    probeEnd();
    return 0;
}
