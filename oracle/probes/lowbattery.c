/*
 * The low battery key: the system queues one once SysBatteryInfo's ticks
 * have run out, a minute after its start, whatever the battery; what
 * SysHandleEvent makes of it, and the thresholds after. Every event but the nil ones, by the tick.
 */

#include "probe.h"

extern UInt16 batteryInfo(Boolean set, UInt16 *warn, UInt16 *critical, Int16 *ticks, UInt8 *kind,
                          Boolean *plugged, UInt8 *percent)
    SYS_TRAP(0xA324);

static void battery(const Char *args)
{
    UInt16 warn, critical;
    Int16 ticks;
    Char *p;

    batteryInfo(false, &warn, &critical, &ticks, 0, 0, 0);
    p = probeNumber(probeResult, warn);
    *p++ = ' ';
    p = probeNumber(p, critical);
    *p++ = ' ';
    probeNumber(p, ((Int32)ticks + 100) / 200);
    probe("SysBatteryInfo", args, probeResult);
}

static void until(UInt32 tick)
{
    EventType event;
    Char args[24], *p;

    while (TimGetTicks() < tick) {
        EvtGetEvent(&event, 50);
        if (event.eType == nilEvent)
            continue;
        /* To the fifth of a second. */
        p = StrCopy(args, "at ");
        probeNumber(args + 3, (TimGetTicks() + 10) / 20);
        p = probeNumber(probeResult, event.eType);
        *p++ = ' ';
        p = probeNumber(p, event.data.keyDown.chr);
        *p++ = ' ';
        p = probeNumber(p, event.data.keyDown.keyCode);
        *p++ = ' ';
        probeNumber(p, event.data.keyDown.modifiers);
        probe("event", args, probeResult);
        battery("before it is handled");
        probeNumber(probeResult, SysHandleEvent(&event));
        probe("SysHandleEvent", "", probeResult);
        battery("handled");
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    battery("at first");
    until(6700);
    battery("at 6700");
    probeEnd();
    return 0;
}
