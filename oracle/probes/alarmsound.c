/*
 * An alarm come due while the system sounds its alarm, a tone, and while the
 * program only looks at the pen and the keys: when it is told.
 */

#include "probe.h"

static UInt32 since;

static void number(const Char *function, const Char *args, Int32 value)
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

static void set(UInt16 seconds)
{
    UInt16 card;
    LocalID self;
    UInt32 now = TimGetSeconds();

    SysCurAppDatabase(&card, &self);
    FtrSet('PrbD', 6, 0);
    FtrSet('PrbD', 7, 0);
    while (TimGetSeconds() == now)
        ;
    begin("");
    AlmSetAlarm(0, self, 1, TimGetSeconds() + seconds, false);
}

static void went(const Char *args)
{
    UInt32 n, at;
    UInt16 i;

    for (i = 6; i < 8; i++) {
        n = at = 0;
        FtrGet('PrbD', i, &n);
        FtrGet('PrbD', i + 10, &at);
        number(i == 6 ? "triggered" : "displayed", args, n);
        if (n)
            number(i == 6 ? "triggered, fifths after" : "displayed, fifths after", args, (at - since + 10) / 20);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd == sysAppLaunchCmdAlarmTriggered || cmd == sysAppLaunchCmdDisplayAlarm) {
        UInt32 n = 0;

        FtrGet('PrbD', cmd, &n);
        FtrSet('PrbD', cmd, n + 1);
        FtrSet('PrbD', cmd + 10, TimGetTicks());
        return 0;
    }
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    set(1);
    SndPlaySystemSound(sndAlarm);
    went("as it sounds");
    polled("after the sound", 300, 20, true);
    went("after the sound");
    {
        Int16 x, y;
        Boolean down;

        set(2);
        while (TimGetTicks() - since < 300) {
            EvtGetPen(&x, &y, &down);
            KeyCurrentState();
        }
        went("looking at the pen");
        polled("after looking", 400, 20, true);
        went("after looking");
    }
    probeEnd();
    return 0;
}
