/*
 * The arrows by the year in the dialog that picks a date, dragged off: in
 * the Date Book, the host taps Go To; drags off the later year's arrow,
 * pictured while off and after; off it and back, pictured after; off the
 * earlier year's, pictured after; holds the later year's, pictured as it
 * is held and after; taps Cancel, pictured; and Applications.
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
    ask(118, 152, 2000);
    pictureLater("goto", 3400);
    stroke("101,23 110,60 80,90", 4000);
    pictureLater("off", 5000);
    pictureLater("later off", 6100);
    stroke("101,23 80,90 101,23", 6800);
    pictureLater("later back", 8900);
    stroke("57,23 60,60 80,90", 9600);
    pictureLater("earlier off", 11700);
    stroke("101,23 101,23 101,23", 12400);
    pictureLater("held", 12600);
    pictureLater("later held", 14500);
    ask(20, 147, 15200);
    pictureLater("cancelled", 16400);
    ask(14, 175, 17000);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
