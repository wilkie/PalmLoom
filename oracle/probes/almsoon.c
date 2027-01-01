/*
 * An alarm of the probe's own set for now and for each of the next four
 * seconds: how long till it is told, and when the alarm's key comes.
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

static void second(void)
{
    UInt32 now = TimGetSeconds();

    while (TimGetSeconds() == now)
        ;
}

static void waited(const Char *args, UInt16 seconds)
{
    EventType e;
    UInt32 since = TimGetSeconds(), until = TimGetTicks() + seconds * 100L;

    FtrSet(NOTE, 0, 0);
    FtrSet(NOTE, 2, 0);
    FtrSet(NOTE, 3, 0);
    while (TimGetTicks() < until) {
        EvtGetEvent(&e, 20);
        if (e.eType == keyDownEvent)
            number("key, seconds after", args, e.data.keyDown.chr * 100L + (TimGetSeconds() - since));
        SysHandleEvent(&e);
    }
    number("triggered", args, noted(0));
    number("triggered, seconds after", args, noted(2) ? noted(2) - since : -1);
    number("displayed", args, noted(3));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char *const name[] = { "0", "1", "2", "3", "4" };
    UInt16 card, i;
    LocalID self;

    if (cmd == sysAppLaunchCmdAlarmTriggered) {
        FtrSet(NOTE, 0, noted(0) + 1);
        FtrSet(NOTE, 2, TimGetSeconds());
        return 0;
    }
    if (cmd == sysAppLaunchCmdDisplayAlarm) {
        FtrSet(NOTE, 3, noted(3) + 1);
        return 0;
    }
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    SysCurAppDatabase(&card, &self);
    for (i = 0; i < 5; i++) {
        second();
        AlmSetAlarm(0, self, i, TimGetSeconds() + i, false);
        waited(name[i], i + 2);
    }
    probeEnd();
    return 0;
}
