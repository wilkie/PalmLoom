/*
 * The emulator's battery after taps in six places, eight seconds apart:
 * SysBatteryInfo's volts each time they change, by the half second. It has
 * no battery, and a read of it is answered with what the pen's last
 * reading left.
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
    probe("pen", "tap 10 10 after 1000", "200");
    probe("pen", "tap 150 10 after 9000", "200");
    probe("pen", "tap 10 150 after 17000", "200");
    probe("pen", "tap 150 150 after 25000", "200");
    probe("pen", "tap 80 40 after 33000", "200");
    probe("pen", "tap 80 120 after 41000", "200");
    start = TimGetTicks();
    while (TimGetTicks() < start + 4900) {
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
