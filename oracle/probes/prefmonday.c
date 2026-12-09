/*
 * The System's SelectDay with weeks beginning on Monday: the clock set to
 * midnight and the week's first day to Monday first; the General panel
 * launched; the host taps Set Date, its calendar, pictured; the 15th,
 * pictured; then Applications, which stops it (oracle/host/record.lua).
 * The week's first day set back after. Screens by hash only.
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
    PrefSetPreference(prefWeekStartDay, 1);
    probeNote("launch");
    pictureLater("launch", 2000);
    ask(113, 53, 2500);
    pictureLater("date", 3500);
    ask(77, 100, 4000);
    pictureLater("chosen", 5000);
    ask(14, 175, 5500);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    PrefSetPreference(prefWeekStartDay, 0);


    probeEnd();
    return 0;
}
