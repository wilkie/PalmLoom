/*
 * HwrBatteryLevel soon after the pen: a second after a tap, again, and
 * three seconds on; then what SysBatteryInfo says after, and the same
 * after a tap elsewhere.
 */

#include "probe.h"

extern UInt16 batteryLevel(void) SYS_TRAP(0xA248);

static void wait(UInt32 until)
{
    EventType event;

    while (TimGetTicks() < until)
        EvtGetEvent(&event, 5);
}

static void level(const Char *when)
{
    probeNumber(probeResult, batteryLevel());
    probe("HwrBatteryLevel", when, probeResult);
}

static void volts(const Char *when)
{
    UInt8 percent;
    UInt16 is = SysBatteryInfo(false, NULL, NULL, NULL, NULL, NULL, &percent);

    probeNumber(probeResult, is);
    probe("volts", when, probeResult);
    probeNumber(probeResult, percent);
    probe("percent", when, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 start;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    probe("pen", "tap 20 40 after 1000", "200");
    probe("pen", "tap 120 40 after 9000", "200");
    start = TimGetTicks();
    wait(start + 200);
    level("after a tap");
    level("again");
    wait(start + 500);
    level("500");
    wait(start + 680);
    volts("680");
    wait(start + 960);
    level("after another");
    wait(start + 1500);
    volts("1500");
    wait(start + 2000);
    volts("2000");
    probeEnd();
    return 0;
}
