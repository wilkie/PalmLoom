/*
 * Small calls, most of them the system's own, that a program may make.
 *
 * * HwrDelay of so many microseconds, a hundred or a thousand times, in
 *   ticks; HwrBatteryLevel, HwrBacklight, HwrPluggedIn, HwrDockSignals.
 * * SysDisableInts and SysRestoreStatus; SysTaskID, SysNewOwnerID till it
 *   has none, SysSetA5, MemDebugMode, KeyResetDoubleTap, TimGetAlarm.
 * * PenScreenToRaw, and its answer given to PenRawToScreen.
 * * EvtWakeup, then a button pressed and a tap made while EvtGetEvent waits, and
 *   a key queued before it.
 */

#include "probe.h"

extern UInt32 taskID(void) SYS_TRAP(0xA09E);
extern UInt16 newOwnerID(void) SYS_TRAP(0xA0A3);
extern UInt16 disableInts(void) SYS_TRAP(0xA0A5);
extern void restoreStatus(UInt16 status) SYS_TRAP(0xA0A6);
extern UInt32 setA5(UInt32 newValue) SYS_TRAP(0xA091);
extern UInt16 debugMode(void) SYS_TRAP(0xA03B);
extern UInt32 getAlarm(void) SYS_TRAP(0xA0FA);
extern UInt16 batteryLevel(void) SYS_TRAP(0xA248);
extern Err delay(UInt32 microseconds) SYS_TRAP(0xA249);
extern Boolean pluggedIn(void) SYS_TRAP(0xA258);
extern Err dockSignals(UInt16 *state) SYS_TRAP(0xA257);
extern Err screenToRaw(PointType *pen) SYS_TRAP(0xA273);
extern Err rawToScreen(PointType *pen) SYS_TRAP(0xA272);
extern Err resetDoubleTap(void) SYS_TRAP(0xA2A3);
extern Boolean backlight(Boolean set, Boolean newState) SYS_TRAP(0xA2EA);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void delays(const Char *args, UInt32 microseconds, Int16 times)
{
    UInt32 was;
    Int16 i;

    was = TimGetTicks();
    while (TimGetTicks() == was)
        ;
    was = TimGetTicks();
    for (i = 0; i < times; i++)
        delay(microseconds);
    number("HwrDelay", args, TimGetTicks() - was);
}

static void raw(const Char *args, Int16 x, Int16 y)
{
    PointType at;
    Char *p;

    at.x = x;
    at.y = y;
    number("PenScreenToRaw", args, screenToRaw(&at));
    p = probeNumber(probeResult, at.x);
    *p++ = ' ';
    probeNumber(p, at.y);
    probe("raw", args, probeResult);
    rawToScreen(&at);
    p = probeNumber(probeResult, at.x);
    *p++ = ' ';
    probeNumber(p, at.y);
    probe("back", args, probeResult);
}

static void events(const Char *name, Int16 count)
{
    EventType e;
    UInt32 was;

    while (count--) {
        was = TimGetTicks();
        EvtGetEvent(&e, 150);
        number("event", name, e.eType);
        number("whole wait", name, TimGetTicks() - was >= 140);
    }
}

static void quiet(void)
{
    EventType e;

    do
        EvtGetEvent(&e, 5);
    while (e.eType != nilEvent);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 a5, old;
    UInt16 status, status2, state = 99;
    Int16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    delays("10 us, 1000 times", 10, 1000);
    delays("100 us, 1000 times", 100, 1000);
    delays("1000 us, 200 times", 1000, 200);
    delays("50000 us, 5 times", 50000, 5);
    number("HwrBatteryLevel", "", batteryLevel());
    number("HwrBacklight", "asked", backlight(false, false));
    number("HwrBacklight", "on", backlight(true, true));
    number("HwrBacklight", "asked, on", backlight(false, false));
    number("HwrBacklight", "off", backlight(true, false));
    number("HwrBacklight", "asked, off", backlight(false, true));
    number("HwrPluggedIn", "", pluggedIn());
    number("HwrDockSignals", "", dockSignals(&state));
    number("state", "HwrDockSignals", state);

    status = disableInts();
    status2 = disableInts();
    restoreStatus(status2);
    restoreStatus(status);
    number("SysDisableInts", "mask", status & 0x0700);
    number("SysDisableInts", "mask again", status2 & 0x0700);
    status = disableInts();
    restoreStatus(status);
    number("SysDisableInts", "mask restored", status & 0x0700);
    number("SysTaskID", "", taskID());
    asm("move.l %%a5,%0" : "=d"(a5));
    old = setA5(a5);
    number("SysSetA5", "same", old == a5);
    number("MemDebugMode", "", debugMode());
    MemSetDebugMode(memDebugModeCheckOnChange);
    number("MemDebugMode", "set", debugMode());
    MemSetDebugMode(0);
    number("KeyResetDoubleTap", "", resetDoubleTap());
    number("TimGetAlarm", "", getAlarm());
    for (i = 0; i < 3; i++)
        number("SysNewOwnerID", "", newOwnerID());

    raw("0,0", 0, 0);
    raw("1,1", 1, 1);
    raw("80,80", 80, 80);
    raw("159,219", 159, 219);
    raw("-3,50", -3, 50);
    raw("37,151", 37, 151);

    number("HwrBatteryLevel", "later", batteryLevel());
    number("HwrBatteryLevel", "again", batteryLevel());
    quiet();
    EvtWakeup();
    probe("button", "press down after 500", "200");
    events("button, woken", 4);
    quiet();
    EvtWakeup();
    probe("pen", "tap 60 60 after 500", "100");
    events("tap, woken", 4);
    quiet();
    EvtWakeup();
    EvtEnqueueKey('b', 0, 0);
    events("queued, woken", 2);
    probe("button", "press up after 500", "200");
    events("button after", 4);
    number("HwrBatteryLevel", "tapped", batteryLevel());
    SysTaskDelay(600);
    number("HwrBatteryLevel", "6 seconds on", batteryLevel());
    probeEnd();
    return 0;
}
