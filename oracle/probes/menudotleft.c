/*
 * The punctuation shift's dot after a stroke with the menu open: in Memo
 * Pad, a memo opened, a tap in the writing area, which shows the dot, and
 * Menu, pictured; a stroke of the writing area, which closes the menu and
 * is written, pictured; the memo's text tapped, pictured; the scroll
 * button down, pictured; the text tapped again, pictured; and
 * Applications, which stops it.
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
    ask(25, 24, 1500);
    ask(56, 178, 2200);
    ask(5, 208, 2900);
    pictureLater("menu", 4100);
    stroke("35,175 75,175 55,175 55,208", 4700);
    pictureLater("written", 6300);
    ask(137, 136, 6800);
    pictureLater("placed", 7600);
    probe("button", "press down after 8100", "200");
    pictureLater("scrolled", 9200);
    ask(60, 60, 9700);
    pictureLater("tapped", 10700);
    ask(14, 175, 11300);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
