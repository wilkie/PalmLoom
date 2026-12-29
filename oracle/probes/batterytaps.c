/*
 * The emulator's battery while the pen keeps being used: a tap every
 * second and a half for 24 seconds, each in a place of its own, and
 * SysBatteryInfo's volts each time they change, by the half second.
 */

#include "probe.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType event;
    UInt32 start;
    UInt16 volts, last = 0;
    Char args[16];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    probe("pen", "tap 10 10 after 1000", "300");
    probe("pen", "tap 57 71 after 2500", "300");
    probe("pen", "tap 104 132 after 4000", "300");
    probe("pen", "tap 11 53 after 5500", "300");
    probe("pen", "tap 58 114 after 7000", "300");
    probe("pen", "tap 105 35 after 8500", "300");
    probe("pen", "tap 12 96 after 10000", "300");
    probe("pen", "tap 59 17 after 11500", "300");
    probe("pen", "tap 106 78 after 13000", "300");
    probe("pen", "tap 13 139 after 14500", "300");
    probe("pen", "tap 60 60 after 16000", "300");
    probe("pen", "tap 107 121 after 17500", "300");
    probe("pen", "tap 14 42 after 19000", "300");
    probe("pen", "tap 61 103 after 20500", "300");
    probe("pen", "tap 108 24 after 22000", "300");
    probe("pen", "tap 15 85 after 23500", "300");
    start = TimGetTicks();
    while (TimGetTicks() < start + 3300) {
        EvtGetEvent(&event, 5);
        volts = SysBatteryInfo(false, NULL, NULL, NULL, NULL, NULL, NULL);
        if (volts == last)
            continue;
        last = volts;
        probeNumber(probeResult, volts);
        probeNumber(args, (TimGetTicks() - start) / 50);
        probe("volts", args, probeResult);
    }
    probeEnd();
    return 0;
}
