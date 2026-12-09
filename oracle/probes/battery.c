/*
 * SysBatteryInfo, as the Launcher asks it to draw its battery gauge:
 * every answer read, set false, twice; then with all pointers nil, and
 * SysBatteryInfoV20. Max ticks by whether written only: the two ROMs
 * differ, 5036 and 5028.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void read(const Char *step)
{
    UInt16 warn = 0xEEEE, critical = 0xEEEE, volts;
    Int16 ticks = -2;
    SysBatteryKind kind = (SysBatteryKind)0xEE;
    Boolean plugged = 0xEE;
    UInt8 percent = 0xEE;

    volts = SysBatteryInfo(false, &warn, &critical, &ticks, &kind, &plugged, &percent);
    number("volts", step, volts);
    number("warn", step, warn);
    number("critical", step, critical);
    number("max ticks written", step, ticks != -2);
    number("kind", step, kind);
    number("plugged in", step, plugged);
    number("percent", step, percent);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    read("first");
    read("again");
    number("volts", "nil", SysBatteryInfo(false, 0, 0, 0, 0, 0, 0));
    number("volts", "v20", SysBatteryInfoV20(false, 0, 0, 0, 0, 0));
    probeEnd();
    return 0;
}
