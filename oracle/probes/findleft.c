/*
 * Find called by its button with no form up, and cancelled: the events
 * left after it, the button or Cancel tapped or held.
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
    begin("find");
    probe("pen", "tap 146 206 after 500", "200");
    probe("pen", "tap 68 146 after 3000", "200");
    polled("find cancelled", 450, 20, false);
    begin("find");
    probe("pen", "tap 146 206 after 500", "1500");
    probe("pen", "tap 68 146 after 4000", "200");
    polled("find held, cancelled", 550, 20, false);
    begin("keyboard");
    probe("pen", "tap 146 206 after 500", "200");
    probe("pen", "tap 68 146 after 3000", "1200");
    polled("find, cancel held", 550, 20, false);
    probeEnd();
    return 0;
}
