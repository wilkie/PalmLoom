/*
 * The pen dragged over SelectDay's days: the Date Book's Go to, pictured,
 * the pen dragged from a day to another, pictured; Go to again and from a
 * day up off the days, pictured; from Cancel to a day, pictured; a day
 * tapped, pictured; then Applications. Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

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

static void stroke(const Char *points, Int32 after)
{
    Char args[80];

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("pen", args, "1000");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID app;
    UInt32 result = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    app = DmFindDatabase(0, "Date Book");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(118, 152, 1500);
    pictureLater("go to", 2500);
    stroke("79,90 99,100", 3100);
    pictureLater("another", 5000);
    ask(118, 152, 5600);
    stroke("79,90 79,30", 6800);
    pictureLater("off", 8700);
    stroke("20,147 79,90", 9300);
    pictureLater("onto", 11200);
    ask(79, 100, 11800);
    pictureLater("tapped", 13000);
    ask(14, 175, 13600);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                 sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
