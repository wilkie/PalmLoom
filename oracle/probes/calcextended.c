/*
 * The extended shift and a tap in a field that cannot be edited: in the
 * Calculator, the host taps 7, writes the extended shift, taps the
 * display, and writes a line up and right, which is an x after the shift,
 * nothing to the Calculator, and the command stroke without, pictured;
 * taps 5 and =, pictured; and Applications, which stops it.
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
    app = DmFindDatabase(0, "Calculator");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(47, 38, 1500);
    pictureLater("seven", 2300);
    stroke("36,172 64,208", 2800);
    ask(62, 6, 4300);
    stroke("40,205 70,175", 5000);
    pictureLater("stroke", 6500);
    ask(80, 74, 7000);
    ask(113, 143, 7600);
    pictureLater("after it", 8600);
    ask(14, 175, 9100);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
