/*
 * The General panel of Preferences setting the clock: the clock set to
 * midnight, the first of 1998, first; launched, pictured; the host taps
 * Set Time, its dialog, pictured; the hour's arrow up, pictured; OK, the
 * time set and shown, pictured; Set Date, its dialog, pictured; the 15th,
 * the date set and shown, pictured; then Applications, which stops it
 * (oracle/host/record.lua). Screens by hash only.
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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID app;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    app = DmFindDatabase(0, "General");
    if (!app) {
        probeEnd();
        return 0;
    }

    TimSetSeconds(0xB0D08D00);
    probeNote("launch");
    pictureLater("launch", 2000);
    ask(113, 35, 2500);
    pictureLater("time", 3500);
    ask(89, 114, 4000);
    pictureLater("raised", 5000);
    ask(25, 146, 5500);
    pictureLater("set", 6500);
    ask(113, 53, 7000);
    pictureLater("date", 8000);
    ask(98, 100, 8500);
    pictureLater("chosen", 9500);
    ask(14, 175, 10000);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");


    probeEnd();
    return 0;
}
