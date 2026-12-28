/*
 * The stroke that moves the insertion point left, a line left and back: in
 * a new memo, the host writes an l and an i, the stroke, pictured, and a
 * u, pictured; then the stroke in the numbers' half, twice, pictured, and
 * a 1, pictured; and taps Applications, which stops it.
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
    stroke("38,172 38,208 65,208", 3000);
    stroke("50,172 50,208", 4600);
    stroke("65,190 35,190 65,190", 6000);
    pictureLater("left", 7800);
    stroke("32,172 50,208 68,172", 8300);
    pictureLater("u", 10200);
    stroke("124,190 98,190 124,190", 10800);
    stroke("124,190 98,190 124,190", 12400);
    pictureLater("numbers left", 14200);
    stroke("122,172 122,208", 14800);
    pictureLater("1", 16400);
    ask(14, 175, 17000);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
