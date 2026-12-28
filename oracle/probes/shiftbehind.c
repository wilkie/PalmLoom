/*
 * The punctuation shift used up in a dialog over a form that shows its dot:
 * Expense, a tap among the letters, pictured; Details, whose alert says no
 * item is selected, a stroke that uses the shift up, and the alert's OK,
 * pictured; a tap again, Show..., a stroke, and its dialog's button,
 * pictured; then Applications. Screens by hash only.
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

    app = DmFindDatabase(0, "Expense");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(60, 190, 1500);
    pictureLater("dot", 2300);
    ask(71, 150, 2900);
    stroke("40,205 70,175", 3900);
    pictureLater("alert", 5400);
    ask(19, 151, 6000);
    pictureLater("after alert", 7000);
    ask(60, 190, 7600);
    pictureLater("dot again", 8400);
    ask(100, 152, 9000);
    stroke("40,205 70,175", 10200);
    pictureLater("dialog", 11700);
    ask(35, 152, 12300);
    pictureLater("after dialog", 13500);
    ask(14, 175, 14100);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                 sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
