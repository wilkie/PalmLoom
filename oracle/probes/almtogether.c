/*
 * Two alarms, one of Memo Pad's database and the probe's own one to four
 * seconds after it: when the probe is told of its own, how many alarm keys
 * come, and when.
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
    LocalID self, other;
    UInt32 now, left;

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
    other = DmFindDatabase(0, "Memo Pad");
    for (i = 1; i < 5; i++) {
        second();
        now = TimGetSeconds();
        AlmSetAlarm(0, other, 1, now + 3, false);
        AlmSetAlarm(0, self, 1, now + 3 + i, false);
        waited(name[i], i + 5);
        number("the other left", name[i], AlmGetAlarm(0, other, &left) != 0);
    }
    probeEnd();
    return 0;
}
