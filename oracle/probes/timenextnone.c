/*
 * Set Time's next field stroke with no time: in the Date Book, the host
 * taps Menu and New Event, the End Time push button, and No Time,
 * pictured; writes the line down and back, pictured; again, pictured; an
 * hour in the list, pictured; taps OK, pictured; and Applications.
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
    Char args[240];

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
    ask(14, 206, 1500);
    ask(35, 19, 3000);
    ask(35, 86, 4500);
    ask(37, 118, 6000);
    pictureLater("no time", 7200);
    stroke("50,172 50,208 50,172", 7800);
    pictureLater("next", 9800);
    stroke("50,172 50,208 50,172", 10400);
    pictureLater("again", 12300);
    ask(105, 87, 12900);
    pictureLater("hour", 14000);
    ask(25, 147, 14500);
    pictureLater("ok", 15900);
    ask(14, 175, 16500);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
