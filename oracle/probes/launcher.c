/*
 * The Launcher, the ROM's, run as a program: the clock set to 1998-01-01
 * at 10:00, that both references show the same; the battery's volts and
 * percent before. The Launcher launched, pictured; the host taps the
 * silkscreen's Menu, pictured; then the Calculator's button, which stops
 * it (oracle/host/record.lua), pictured after; the volts and percent
 * after. Its icons and names are the ROM's programs' and the probe's own.
 * Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void ask(Int16 x, Int16 y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    if (after) {
        StrCopy(p, " after ");
        probeNumber(p + 7, after);
    }
    probeNumber(probeResult, 200);
    probe("pen", args, probeResult);
}

/* Twenty items, "Task 01" to "Task 20", priority 5, no due date, no
 * note, after the ROM's, Unfiled. */
UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID memo;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    memo = DmFindDatabase(0, "Launcher");
    if (!memo) {
        probeEnd();
        return 0;
    }
    {
        UInt8 percent = 0xEE;

        number("volts", "before", SysBatteryInfo(false, 0, 0, 0, 0, 0, &percent));
        number("percent", "before", percent);
    }
    /* 1998-01-01 at 10:00, that both references' clocks agree. */
    TimSetSeconds(0xB0D08D00UL + 36000UL);
    probeNote("launch");
    pictureLater("launch", 2000);
    ask(14, 206, 2500);
    pictureLater("menu", 3500);
    ask(146, 175, 4500);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    {
        UInt8 percent = 0xEE;

        number("volts", "after", SysBatteryInfo(false, 0, 0, 0, 0, 0, &percent));
        number("percent", "after", percent);
    }
    probeEnd();
    return 0;
}
