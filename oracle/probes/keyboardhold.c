/*
 * The System's keyboard's arrows held, and dragged off and back: in Memo
 * Pad, the host taps the first memo, longer than the keyboard's field
 * shows, then "abc", the keyboard at its end; holds the up arrow, pictured
 * as it is held and after; holds the down arrow, pictured as it is held
 * and after; drags off the up arrow and back, pictured while off and
 * after; drags off the down arrow, pictured; taps Done; and Applications,
 * which stops it.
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
    ask(60, 23, 1500);
    ask(33, 214, 3000);
    pictureLater("keyboard", 4200);
    stroke("150,143 150,143 150,143", 5000);
    pictureLater("up held", 5200);
    pictureLater("up", 6900);
    stroke("150,151 150,151 150,151", 7500);
    pictureLater("down held", 7700);
    pictureLater("down", 9400);
    stroke("150,143 100,100 150,143", 10000);
    pictureLater("off", 10700);
    pictureLater("back", 11900);
    stroke("150,151 120,150 90,150", 12500);
    pictureLater("down off", 14400);
    ask(17, 147, 15000);
    ask(14, 175, 16500);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
