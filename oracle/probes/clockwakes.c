/*
 * What setting the clock does besides: what waits is woken, so that what
 * ends the next wait comes after a nil event, as after EvtWakeup; the
 * auto-off time is begun again; and the seconds read after, set to the
 * first of a minute and to others. PilotSenso, run after the clock was
 * set, leaves its title at the nil event.
 */

#include "probe.h"

static UInt32 since;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* The first events of a wait, and the fifth of a second each came in. */
static void waited(const Char *args, Int32 timeout, UInt16 events)
{
    EventType e;
    Char *p;

    while (events--) {
        EvtGetEvent(&e, timeout);
        p = probeNumber(probeResult, e.eType);
        StrCopy(p, " at ");
        probeNumber(p + 4, (TimGetTicks() - since + 10) / 20);
        probe("event", args, probeResult);
        SysHandleEvent(&e);
    }
    do {
        EvtGetEvent(&e, 30);
        SysHandleEvent(&e);
    } while (e.eType != nilEvent);
}

static void begin(void)
{
    EvtFlushPenQueue();
    EvtFlushKeyQueue();
    since = TimGetTicks();
}

static void second(const Char *args, UInt32 minute, UInt32 to)
{
    UInt32 now;

    TimSetSeconds(minute + to);
    now = TimGetSeconds();
    number("read at once", args, now - minute);
    SysTaskDelay(150);
    now = TimGetSeconds();
    number("read after", args, now - minute);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 minute;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    waited("launched", 30, 1);

    begin();
    probe("pen", "tap 80 90 after 1000", "200");
    waited("pen, not set", 300, 2);
    begin();
    TimSetSeconds(TimGetSeconds());
    probe("pen", "tap 80 90 after 1000", "200");
    waited("pen, set", 300, 3);
    begin();
    TimSetSeconds(TimGetSeconds());
    probe("key", "type a after 1000", "100");
    waited("key, set", 300, 2);
    begin();
    TimSetSeconds(TimGetSeconds());
    probe("pen", "tap 80 90 after 1000", "200");
    waited("pen, set, for ever", evtWaitForever, 3);

    /* Off at four seconds, or four after the clock is set. */
    PrefSetPreference(prefHard1CharAppCreator, 'Prob');
    begin();
    SysSetAutoOffTime(4);
    EvtResetAutoOffTimer();
    probe("button", "press 1 after 8000", "300");
    SysTaskDelay(300);
    TimSetSeconds(TimGetSeconds());
    waited("off", 250, 1);
    waited("off, on", 400, 1);
    number("fifths", "off", (TimGetTicks() - since + 10) / 20);
    SysSetAutoOffTime(0);

    minute = 3029529600UL;
    second("10", minute, 10);
    second("1", minute, 1);
    second("0", minute, 0);
    second("59", minute, 59);
    second("the next 0", minute, 60);
    probeEnd();
    return 0;
}
