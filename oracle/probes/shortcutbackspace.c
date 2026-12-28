/*
 * A backspace written in a shortcut's name: in a new memo, the shortcut
 * stroke, l and a backspace, pictured, then b and r, breakfast's, pictured;
 * the shortcut stroke and a backspace, pictured, then l and u, no longer
 * lunch's, pictured; and Applications. Screens by hash only.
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
    Char args[160];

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
    ask(18, 152, 1500);
    stroke("35,190 65,190 50,172 50,208", 2500);
    stroke("40,172 40,208 60,208", 3800);
    pictureLater("l", 5200);
    stroke("65,190 35,190", 5800);
    pictureLater("backspace", 7200);
    stroke("38,172 38,208 38,172 58,180 40,190 60,199 38,208", 7800);
    stroke("38,208 38,172 60,180 38,190 62,208", 9100);
    pictureLater("br", 10700);
    stroke("35,190 65,190 50,172 50,208", 11300);
    stroke("65,190 35,190", 12600);
    pictureLater("ended", 14000);
    stroke("40,172 40,208 60,208", 14600);
    stroke("38,172 38,206 62,206 62,172", 15900);
    pictureLater("lu", 17250);
    ask(14, 175, 18100);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                 sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
