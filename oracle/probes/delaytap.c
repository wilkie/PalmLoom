/*
 * SysTaskDelay with something coming meanwhile, as a game waits between
 * its frames: a tap wholly within the delay, one that lasts past it, a
 * key, a hard button, and nothing; what EvtGetPen says right after, the
 * ticks passed, and the events that come then.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void delay(const Char *name, Int32 ticks)
{
    UInt32 start = TimGetTicks();
    EventType e;
    Int16 x, y, quiet = 0, i;
    Boolean down;
    Char *p;

    number("SysTaskDelay", name, SysTaskDelay(ticks));
    number("ticks passed", name, (Int32)(TimGetTicks() - start));
    EvtGetPen(&x, &y, &down);
    p = probeNumber(probeResult, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    *p++ = ' ';
    probeNumber(p, down);
    probe("EvtGetPen", name, probeResult);
    number("EvtSysEventAvail", name, EvtSysEventAvail(true));
    for (i = 0; i < 200 && quiet < 12; i++) {
        EvtGetEvent(&e, 5);
        if (e.eType == nilEvent) {
            quiet++;
            continue;
        }
        p = probeNumber(probeResult, e.eType);
        *p++ = ' ';
        p = probeNumber(p, e.screenX);
        *p++ = ' ';
        p = probeNumber(p, e.screenY);
        *p++ = ' ';
        p = probeNumber(p, e.penDown);
        if (e.eType == keyDownEvent) {
            *p++ = ' ';
            p = probeNumber(p, e.data.keyDown.chr);
        }
        probe("event", name, probeResult);
        SysHandleEvent(&e);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    probeNote("within");
    probe("pen", "tap 50 60 after 300", "200");
    delay("within", 120);
    probeNote("past");
    probe("pen", "tap 80 90 after 300", "1500");
    delay("past", 100);
    probeNote("keys");
    probe("key", "type ab after 300", "0");
    delay("keys", 100);
    probeNote("button");
    probe("button", "press down after 300", "200");
    delay("button", 100);
    probeNote("none");
    delay("none", 50);
    probeEnd();
    return 0;
}
