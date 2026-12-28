/*
 * "Command:" over an insertion point: the Address Book's list, its Look Up
 * line at the bottom left; the host opens Find, pictured, and cancels it,
 * pictured; writes the command stroke, pictured; taps a blank place, which
 * takes "Command:" away, pictured twice, half a blink apart; opens Find
 * again, pictured, and cancels it, pictured; writes an a, pictured; and
 * Applications, which stops it.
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
    app = DmFindDatabase(0, "Address Book");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(149, 194, 1500);
    pictureLater("find", 2700);
    ask(69, 146, 3200);
    pictureLater("cancelled", 4200);
    stroke("40,205 70,175", 4700);
    pictureLater("command", 6200);
    ask(80, 110, 6500);
    pictureLater("gone", 7300);
    pictureLater("gone later", 7800);
    ask(149, 194, 8300);
    pictureLater("find again", 9500);
    ask(69, 146, 10000);
    pictureLater("cancelled again", 11000);
    stroke("35,208 50,172 65,208", 11500);
    pictureLater("written", 13200);
    ask(14, 175, 13800);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
