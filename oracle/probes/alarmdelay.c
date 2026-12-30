/*
 * An alarm come due while the program is in SysTaskDelay: how long the
 * delay takes, when the launch comes that tells of it, and the key after;
 * then one in a delay that ends before it is due.
 */

#include "probe.h"

#define NOTE 'PrbD'

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Int32 noted(UInt16 at)
{
    UInt32 value = 0;

    FtrGet(NOTE, at, &value);
    return value;
}

static void events(const Char *args)
{
    EventType e;
    UInt16 i;

    for (i = 0; i < 6; i++) {
        EvtGetEvent(&e, 25);
        if (e.eType != nilEvent)
            number("event", args, e.eType * 1000L + (e.eType == keyDownEvent ? e.data.keyDown.chr : 0));
        SysHandleEvent(&e);
    }
    number("launches after the events", args, noted(0));
    number("the last's command", args, noted(1));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 card;
    LocalID self;
    UInt32 since, now;

    if (cmd == sysAppLaunchCmdAlarmTriggered || cmd == sysAppLaunchCmdDisplayAlarm) {
        FtrSet(NOTE, 0, noted(0) + 1);
        FtrSet(NOTE, 1, cmd);
        if (cmd == sysAppLaunchCmdAlarmTriggered)
            FtrSet(NOTE, 2, TimGetTicks());
        return 0;
    }
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    FtrSet(NOTE, 0, 0);
    SysCurAppDatabase(&card, &self);
    now = TimGetSeconds();
    AlmSetAlarm(0, self, 1, now + 2, false);
    since = TimGetTicks();
    SysTaskDelay(400);
    number("SysTaskDelay", "ticks of 400", (TimGetTicks() - since) / 4);
    number("launches", "after the delay", noted(0));
    events("after the delay");
    number("triggered", "after the delay ended", noted(2) >= since + 395);
    AlmSetAlarm(0, self, 2, TimGetSeconds() + 3, false);
    SysTaskDelay(100);
    number("launches", "before it is due", noted(0));
    SysTaskDelay(300);
    number("launches", "after a second delay", noted(0));
    number("AlmGetAlarm", "after", AlmGetAlarm(0, self, &now) != 0);
    events("after the second");
    probeEnd();
    return 0;
}
