/*
 * A dialog's buttons under a dragged pen: Memo Pad, the silkscreen's Find,
 * the pen dragged from the memos above the dialog to its OK, pictured; from
 * its Cancel to its OK, pictured; and within Cancel, pictured; then
 * Applications. Screens by hash only.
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
    ask(146, 206, 1500);
    stroke("6,60 7,100 20,147", 2700);
    pictureLater("onto", 4500);
    stroke("71,147 50,147 20,147", 5100);
    pictureLater("across", 6900);
    stroke("60,147 70,147", 7500);
    pictureLater("within", 9300);
    ask(14, 175, 9900);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                 sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
