/*
 * Memo Pad's scroll bar as the text shown changes and its top line does
 * not: the first memo opened, its first line tapped, and pictured after an
 * i written, after a linefeed, after a backspace that joins the lines
 * again, and after another linefeed; then Applications. Screens by hash
 * only.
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

    app = DmFindDatabase(0, "Memo Pad");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(60, 23, 1500);
    ask(50, 23, 2700);
    pictureLater("opened", 3400);
    stroke("50,172 50,208", 4000);
    pictureLater("i", 5400);
    stroke("64,172 36,208", 6000);
    pictureLater("linefeed", 7400);
    stroke("70,190 30,190", 8000);
    pictureLater("joined", 9400);
    stroke("64,172 36,208", 10000);
    pictureLater("linefeed again", 11400);
    ask(14, 175, 12000);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                 sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
