/*
 * What wakes the device and what the program finds then: asleep by
 * SysSleep, woken by the first hard button, the
 * others being more than the emulator can take, and by an alarm.
 */

#include "probe.h"

static UInt16 rang, shown;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* The events that come in the next so many ticks: each's kind, a key's
   character and modifiers. */
static void events(const Char *name, UInt32 ticks, Boolean handled)
{
    static Char kinds[200];
    Char *p = kinds;
    EventType e;
    UInt32 till = TimGetTicks() + ticks;

    while (TimGetTicks() < till) {
        EvtGetEvent(&e, 10);
        if (e.eType == nilEvent)
            continue;
        if (p < kinds + 170) {
            p = probeNumber(p, e.eType);
            if (e.eType == keyDownEvent) {
                *p++ = ':';
                p = probeNumber(p, e.data.keyDown.chr);
                *p++ = ':';
                p = probeNumber(p, e.data.keyDown.modifiers);
            }
            *p++ = ' ';
        }
        /* The button's own key would leave the program. */
        if (handled && !(e.eType == keyDownEvent && e.data.keyDown.chr >= 0x200))
            SysHandleEvent(&e);
    }
    *p = 0;
    probe("events", name, kinds);
}

static void slept(const Char *name, Boolean handled)
{
    UInt32 seconds, ticks;

    SysTaskDelay(100);
    seconds = TimGetSeconds();
    ticks = TimGetTicks();
    SysSleep(false, false);
    ticks = TimGetTicks() - ticks;
    seconds = TimGetSeconds() - seconds;
    number("seconds asleep, by fives", name, (seconds + 1) / 5);
    number("ticks counted", name, ticks / 10);
    number("KeyCurrentState", name, KeyCurrentState());
    events(name, 100, handled);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 card;
    LocalID own;
    UInt32 ref;

    if (cmd == sysAppLaunchCmdAlarmTriggered && (launchFlags & sysAppLaunchFlagSubCall))
        rang++;
    if (cmd == sysAppLaunchCmdDisplayAlarm && (launchFlags & sysAppLaunchFlagSubCall))
        shown++;
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    SysCurAppDatabase(&card, &own);
    events("first", 50, false);
    probe("button", "press 1 after 4000", "300");
    slept("the first button", false);
    probe("button", "press 1 after 4000", "1500");
    slept("held", false);
    probe("button", "press up after 2500", "300");
    probe("button", "press 1 after 5000", "300");
    slept("a scroll button, then the first", false);
    /* On the minute, as the Date Book's are. */
    ref = (TimGetSeconds() / 60 + 1) * 60;
    TimSetSeconds(ref + 54);
    AlmSetAlarm(0, own, 76, ref + 60, true);
    slept("an alarm on the minute", true);
    number("alarms triggered", "an alarm on the minute", rang);
    /* Within a minute, which turns ten seconds after. */
    ref = (TimGetSeconds() / 60 + 1) * 60;
    TimSetSeconds(ref + 44);
    AlmSetAlarm(0, own, 77, ref + 50, true);
    slept("an alarm", true);
    number("on the minute", "an alarm", (TimGetSeconds() - ref) / 2);
    number("alarms triggered", "an alarm", rang);
    number("alarms shown", "an alarm", shown);
    AlmSetAlarm(0, own, 78, TimGetSeconds() + 60, true);
    probe("button", "press 1 after 4000", "300");
    slept("an alarm later", false);
    number("AlmGetAlarm", "an alarm later", AlmGetAlarm(0, own, &ref) != 0);
    probeEnd();
    return 0;
}
