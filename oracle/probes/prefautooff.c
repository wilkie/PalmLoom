/*
 * The General panel of Preferences changing Auto-off: the clock set to
 * midnight first, as for the other panels; launched, pictured; the host
 * taps Auto-off after, its list, pictured; 3 minutes, pictured; then
 * Applications, which stops it (oracle/host/record.lua). Auto-off read
 * after, and set back to 2. Screens by hash only.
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
    ask(110, 72, 2500);
    pictureLater("list", 3500);
    ask(110, 93, 4000);
    pictureLater("three", 5000);
    ask(14, 175, 5500);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    number("auto-off", "", (Int32)PrefGetPreference(prefAutoOffDuration));
    PrefSetPreference(prefAutoOffDuration, 2);
    picture("after");


    probeEnd();
    return 0;
}
