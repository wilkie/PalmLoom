/*
 * The pen down in a menu opened after the command stroke, before
 * "Command:" times out: Address Book launched, the host taps its first
 * record, the view pictured; writes the command stroke and taps the
 * silkscreen's Menu, pictured; taps the bar's Options, pictured; taps
 * below the menu, pictured; writes the command stroke and taps Menu
 * again, pictured; taps the pull-down's first item, Font, pictured, and
 * later; the Font dialog's Cancel, pictured; and Applications, which stops Address Book, pictured. Screens by hash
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
    app = DmFindDatabase(0, "Address Book");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(40, 23, 1500);
    pictureLater("view", 2500);
    stroke("40,205 70,175", 3000);
    ask(23, 202, 4300);
    pictureLater("menu", 4800);
    ask(70, 6, 5100);
    pictureLater("options", 6000);
    ask(100, 100, 6500);
    pictureLater("closed", 7500);
    stroke("40,205 70,175", 8000);
    ask(23, 202, 9300);
    pictureLater("menu2", 9800);
    ask(60, 19, 10100);
    pictureLater("item", 11000);
    pictureLater("later", 13000);
    ask(68, 147, 13500);
    pictureLater("cancelled", 14500);
    ask(14, 175, 15000);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("stopped");
    probeEnd();
    return 0;
}
