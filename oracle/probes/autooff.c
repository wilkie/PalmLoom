/*
 * The device turning itself off: the key its timer queues once nothing has
 * been done for as long as the auto-off time, when it comes, what holds it
 * off, and the program going on as a button wakes it.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* Each event that comes in so many ticks, and how many ticks in, to ten;
   handled, the system's keys take their effect. */
static void events(const Char *name, UInt32 ticks, Boolean handled)
{
    static Char kinds[300];
    Char *p = kinds;
    EventType e;
    UInt32 from = TimGetTicks();

    while (TimGetTicks() < from + ticks) {
        EvtGetEvent(&e, 25);
        if (e.eType == nilEvent)
            continue;
        if (p < kinds + 100) {
            p = probeNumber(p, e.eType);
            if (e.eType == keyDownEvent) {
                *p++ = ':';
                p = probeNumber(p, e.data.keyDown.chr);
                *p++ = ':';
                p = probeNumber(p, e.data.keyDown.modifiers);
            }
            *p++ = '@';
            p = probeNumber(p, (TimGetTicks() - from) / 10);
            *p++ = ' ';
        }
        if (handled && !(e.eType == keyDownEvent && e.data.keyDown.chr >= 0x200))
            SysHandleEvent(&e);
    }
    *p = 0;
    probe("events", name, kinds);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 seconds;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    number("SysSetAutoOffTime", "7", SysSetAutoOffTime(7));
    EvtResetAutoOffTimer();
    events("idle, not handled", 1300, false);
    for (i = 0; i < 4; i++) {
        EvtResetAutoOffTimer();
        SysTaskDelay(300);
    }
    events("reset every three seconds", 100, false);
    EvtResetAutoOffTimer();
    seconds = TimGetSeconds();
    probe("button", "press 1 after 15000", "300");
    events("idle, off, woken", 1400, true);
    number("seconds, 15 or more", "off", TimGetSeconds() - seconds >= 15);
    SysSetAutoOffTime(0);
    events("never", 900, true);
    probeEnd();
    return 0;
}
