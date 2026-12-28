/*
 * A key of the on-screen keyboard dragged off: in a new memo, the host
 * taps abc, pictured; drags from one key to another, pictured on the first,
 * off it and lifted; drags within a key, pictured on it; drags from shift
 * off it, pictured; taps Done, pictured; and Applications, which stops it.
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
    app = DmFindDatabase(0, "Memo Pad");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(20, 152, 1500);
    ask(38, 212, 3000);
    pictureLater("keyboard", 4400);
    stroke("57,85 100,85 130,98", 5000);
    pictureLater("pressed", 5150);
    pictureLater("off", 5700);
    pictureLater("lifted", 6500);
    stroke("56,85 57,86 58,87", 7000);
    pictureLater("within", 8400);
    stroke("12,126 12,100 12,60", 9000);
    pictureLater("shift", 10400);
    ask(20, 146, 11000);
    pictureLater("done", 12200);
    ask(14, 175, 13000);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
