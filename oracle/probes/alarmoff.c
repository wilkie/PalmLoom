/*
 * Alarms going off: the probe sets its own, three seconds ahead, and
 * waits for events, each given to SysHandleEvent; each launch an alarm
 * gives it, a subcall without globals, is noted in features, its
 * command, block and flags. The first alarm, reference 0x77, comes as
 * sysAppLaunchCmdAlarmTriggered, then the alarm key, which SysHandleEvent
 * takes and shows as sysAppLaunchCmdDisplayAlarm; the second, 0x78,
 * purged when triggered, comes as no key and no display. Each alarm's
 * seconds are recorded from when it was set. Pictured after.
 */

#include "probe.h"
#include "picture.h"

#define NOTE 'PrbA'

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void note(UInt16 cmd, UInt32 ref, UInt32 seconds, UInt16 flags, UInt8 extra)
{
    UInt32 count = 0;
    FtrGet(NOTE, 0, &count);
    FtrSet(NOTE, (UInt16)(1 + count * 5), cmd);
    FtrSet(NOTE, (UInt16)(2 + count * 5), ref);
    FtrSet(NOTE, (UInt16)(3 + count * 5), seconds);
    FtrSet(NOTE, (UInt16)(4 + count * 5), flags);
    FtrSet(NOTE, (UInt16)(5 + count * 5), extra);
    FtrSet(NOTE, 0, count + 1);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 card, i;
    LocalID self;
    UInt32 now, first, second, count = 0;
    EventType e;

    if (cmd == sysAppLaunchCmdAlarmTriggered) {
        SysAlarmTriggeredParamType *p = cmdPBP;
        if (p->ref == 0x78UL)
            p->purgeAlarm = true;
        note(cmd, p->ref, p->alarmSeconds, launchFlags, p->purgeAlarm);
        return 0;
    }
    if (cmd == sysAppLaunchCmdDisplayAlarm) {
        SysDisplayAlarmParamType *p = cmdPBP;
        note(cmd, p->ref, p->alarmSeconds, launchFlags, p->soundAlarm);
        return 0;
    }
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    FtrSet(NOTE, 0, 0);
    SysCurAppDatabase(&card, &self);
    now = first = TimGetSeconds();
    number("AlmSetAlarm", "first", AlmSetAlarm(0, self, 0x77UL, now + 3, false));
    for (i = 0; i < 12; i++) {
        EvtGetEvent(&e, 50);
        if (e.eType == nilEvent)
            continue;
        number("event", "type", e.eType);
        if (e.eType == keyDownEvent) {
            number("key", "chr", e.data.keyDown.chr);
            number("key", "keyCode", e.data.keyDown.keyCode);
            number("key", "modifiers", e.data.keyDown.modifiers);
            {
                UInt32 n = 0;
                FtrGet(NOTE, 0, &n);
                number("launches before", "", (Int32)n);
            }
        }
        number("SysHandleEvent", "", SysHandleEvent(&e));
        if (e.eType == appStopEvent)
            break;
    }
    {
        UInt32 n = 0;
        FtrGet(NOTE, 0, &n);
        number("launches", "first", (Int32)n);
    }
    now = second = TimGetSeconds();
    number("AlmSetAlarm", "second", AlmSetAlarm(0, self, 0x78UL, now + 3, false));
    for (i = 0; i < 12; i++) {
        EvtGetEvent(&e, 50);
        if (e.eType == nilEvent)
            continue;
        number("event", "type", e.eType);
        if (e.eType == keyDownEvent) {
            number("key", "chr", e.data.keyDown.chr);
            number("key", "keyCode", e.data.keyDown.keyCode);
            number("key", "modifiers", e.data.keyDown.modifiers);
            {
                UInt32 n = 0;
                FtrGet(NOTE, 0, &n);
                number("launches before", "", (Int32)n);
            }
        }
        number("SysHandleEvent", "", SysHandleEvent(&e));
        if (e.eType == appStopEvent)
            break;
    }
    picture("waited");
    FtrGet(NOTE, 0, &count);
    number("launches", "", (Int32)count);
    for (i = 0; i < count; i++) {
        UInt32 v, ref = 0;
        Char args[8];
        UInt16 k;
        static const Char *names[5] = {"cmd", "ref", "seconds", "flags", "extra"};
        probeNumber(args, i);
        for (k = 0; k < 5; k++) {
            FtrGet(NOTE, (UInt16)(1 + i * 5 + k), &v);
            if (k == 1)
                ref = v;
            if (k == 2)
                v -= ref == 0x78UL ? second : first;
            number(names[k], args, (Int32)v);
        }
    }
    {
        UInt32 ref = 0;
        number("AlmGetAlarm", "after", (Int32)AlmGetAlarm(0, self, &ref));
    }
    FtrUnregister(NOTE, 0);
    probeEnd();
    return 0;
}
