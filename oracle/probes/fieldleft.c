/*
 * A drag begun in a field and lifted above or below it: the Address Book's
 * New, a last name typed, pictured; the pen dragged along it and down out of
 * it, pictured; from its end along it and up out of it, pictured; straight
 * down out of it, pictured; then Applications. Screens by hash only.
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

    app = DmFindDatabase(0, "Address Book");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(107, 153, 1500);
    probe("key", "type Lunchtime after 2300", "0");
    pictureLater("typed", 4750);
    stroke("52,23 75,23 80,60", 5100);
    pictureLater("down", 6700);
    stroke("90,23 60,23 55,6", 7300);
    pictureLater("up", 9100);
    stroke("70,23 72,60", 9700);
    pictureLater("straight", 11500);
    ask(14, 175, 12100);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                 sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
