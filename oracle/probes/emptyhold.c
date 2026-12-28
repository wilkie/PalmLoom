/*
 * The pen held in an empty line within a text: in the first memo, the host
 * holds it in the empty line after the title and lifts it, the insertion
 * point pictured three times in the 1.3 seconds after; then in the empty line
 * further on, pictured so; and taps Applications, which stops it.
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
    ask(60, 24, 1500);
    stroke("69,31 73,32 77,33", 3500);
    pictureLater("first 1", 5280);
    pictureLater("first 2", 5680);
    pictureLater("first 3", 6180);
    stroke("69,86 73,87 77,88", 6700);
    pictureLater("second 1", 8430);
    pictureLater("second 2", 8880);
    pictureLater("second 3", 9380);
    ask(14, 175, 10000);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
