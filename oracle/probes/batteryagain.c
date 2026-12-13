/*
 * SysBatteryInfo read again: the volts and the percent 300 ticks after
 * the probe starts, waiting in SysTaskDelay, then 700, 3,000 and 6,000.
 * The emulator's battery is read first some 136 ticks after the start
 * (`battery`), and again 500 ticks after that: 2.24 volts and 19 percent
 * between, 3.27 and full after, by every tick, at the reference's ticks
 * 640 and 630, the pen not put down (`batterypen`).
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void read(const Char *when)
{
    UInt8 percent = 0xEE;
    UInt16 volts = SysBatteryInfo(false, 0, 0, 0, 0, 0, &percent);

    number("volts", when, volts);
    number("percent", when, percent);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 start;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    start = TimGetTicks();
    SysTaskDelay(300);
    read("300");
    SysTaskDelay(start + 700 - TimGetTicks());
    read("700");
    SysTaskDelay(start + 3000 - TimGetTicks());
    read("3000");
    SysTaskDelay(start + 6000 - TimGetTicks());
    read("6000");
    probeEnd();
    return 0;
}
