/*
 * A return written in Mail's new message, whose To line grows by a line:
 * the body, the last row, is pushed past the table's foot and shown again
 * shorter. The host taps New, pictured; writes a return, pictured; writes
 * another, which adds none, pictured; taps the body and writes an l,
 * pictured; and Applications, which stops it.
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
    app = DmFindDatabase(0, "Mail");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(10, 154, 1500);
    pictureLater("new", 2700);
    stroke("64,172 36,208", 3200);
    pictureLater("return", 5000);
    stroke("64,172 36,208", 5500);
    pictureLater("another", 7300);
    ask(80, 77, 7800);
    stroke("38,172 38,208 65,208", 8600);
    pictureLater("body", 10400);
    ask(14, 175, 11000);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
