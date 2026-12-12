/*
 * SysUIBusy, read, set and read again, cleared and read; then the pen's
 * calibration as the Digitizer panel sets it: PenResetCalibration, its
 * error; PenCalibrate with digitizer points that increase, (10,10) and
 * (149,149), on the screen's the same, its error; with ones that
 * decrease, (149,149) and (10,10), its error; increasing again, as the
 * panel leaves it; then EvtFlushPenQueue, its error.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Err calibrate(Int16 a, Int16 b)
{
    PointType dig[2], scr[2];

    dig[0].x = dig[0].y = a;
    dig[1].x = dig[1].y = b;
    scr[0].x = scr[0].y = 10;
    scr[1].x = scr[1].y = 149;
    return PenCalibrate(&dig[0], &dig[1], &scr[0], &scr[1]);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    number("busy", "read", SysUIBusy(false, false));
    number("busy", "set", SysUIBusy(true, true));
    number("busy", "read after set", SysUIBusy(false, false));
    number("busy", "cleared", SysUIBusy(true, false));
    number("busy", "read after cleared", SysUIBusy(false, false));
    number("reset", "", PenResetCalibration());
    number("calibrated", "increasing", calibrate(10, 149));
    number("calibrated", "decreasing", calibrate(149, 10));
    number("calibrated", "increasing again", calibrate(10, 149));
    number("flushed", "", EvtFlushPenQueue());
    probeEnd();
    return 0;
}
