/*
 * The menu opened after the command stroke, and the pen down outside it:
 * Address Book launched, the host taps its first record, the view
 * pictured; writes the command stroke, pictured; taps the silkscreen's
 * Menu, pictured; taps the record's text, outside the menu, before
 * "Command:" times out, pictured;
 * taps it again, pictured; and Applications, which stops Address Book,
 * pictured.
 * Screens by hash only.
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
    stroke("40,205 70,175", 4800);
    pictureLater("command", 6000);
    ask(23, 202, 6000);
    pictureLater("menu", 6600);
    ask(57, 142, 6800);
    pictureLater("after", 8400);
    ask(57, 142, 8800);
    pictureLater("edit", 10000);
    ask(14, 175, 10800);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("stopped");
    probeEnd();
    return 0;
}
