/*
 * Graffiti Help's arrows held: in Security, the host taps Find, Menu and
 * Graffiti Help; holds its down arrow, pictured twice as it is held and
 * after; holds its up arrow, pictured after; drags from the down arrow off
 * it and back, pictured while off and after; drags off the up arrow,
 * pictured after; taps Done, pictured; and Applications, which stops it.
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
    ask(147, 206, 2000);
    ask(14, 206, 3200);
    ask(60, 90, 4400);
    stroke("152,152 152,152 152,152", 6200);
    pictureLater("held", 6380);
    pictureLater("held on", 6950);
    pictureLater("down", 8300);
    stroke("152,144 152,144 152,144", 9000);
    pictureLater("up", 11100);
    stroke("152,152 100,152 152,152", 11800);
    pictureLater("off", 12400);
    pictureLater("back", 13900);
    stroke("152,144 120,120 80,100", 14600);
    pictureLater("up off", 16700);
    ask(25, 150, 17400);
    pictureLater("done", 18600);
    ask(14, 175, 19200);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
