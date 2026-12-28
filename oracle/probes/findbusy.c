/*
 * Find's search stopped by a tap late in it: in Security, the host opens
 * Find, writes a u, taps OK, and taps a place beside its buttons as the
 * later programs are searched, pictured; taps Find More, pictured; and
 * Cancel, pictured; and Applications, which stops it. How far the search
 * had come says how long each program takes to be asked.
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
    app = DmFindDatabase(0, "Security");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(149, 194, 1500);
    stroke("38,172 38,206 62,206 62,172", 2700);
    pictureLater("typed", 4550);
    ask(25, 149, 4800);
    ask(140, 147, 5540);
    pictureLater("stopped", 6800);
    ask(92, 146, 7300);
    pictureLater("more", 9400);
    ask(30, 146, 9900);
    pictureLater("cancelled", 11000);
    ask(14, 175, 11600);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
