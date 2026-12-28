/*
 * The previous field's stroke under the upper shift: the Date Book's 9:00
 * tapped and an i written; the shift's stroke, pictured; the stroke down and
 * up, pictured, and an i, pictured; then Applications. Screens by hash only.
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

    app = DmFindDatabase(0, "Date Book");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(80, 52, 1500);
    stroke("50,172 50,208", 2500);
    pictureLater("i", 4000);
    stroke("50,208 50,172", 4600);
    pictureLater("shift", 6100);
    stroke("50,172 50,208 50,172", 6700);
    pictureLater("previous", 8200);
    stroke("50,172 50,208", 8800);
    pictureLater("i after", 10300);
    ask(14, 175, 10900);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                 sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
