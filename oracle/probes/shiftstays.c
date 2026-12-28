/*
 * Graffiti's punctuation shift kept: in the Address List, a tap below its
 * names, which gives the table the focus, so that no keyboard opens, a tap
 * among the letters, then the letters' keyboard button, pictured, and a
 * second tap, pictured; New, a tap among the letters, a phone's label, its list
 * pictured, a tap outside the list, pictured, and a second tap, pictured;
 * another tap, the list again, an n written, pictured, and a tap outside,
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

    app = DmFindDatabase(0, "Address Book");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(39, 45, 1000);
    ask(60, 190, 1600);
    pictureLater("dot", 2300);
    ask(35, 214, 2900);
    pictureLater("button", 3700);
    ask(60, 190, 4300);
    pictureLater("second tap", 5100);
    ask(107, 153, 5700);
    pictureLater("new", 6900);
    ask(60, 190, 7500);
    pictureLater("new dot", 8300);
    ask(30, 74, 8900);
    pictureLater("list", 9900);
    ask(130, 100, 10500);
    pictureLater("list gone", 11300);
    ask(60, 190, 11900);
    pictureLater("last tap", 12700);
    ask(60, 190, 13300);
    ask(30, 74, 14100);
    stroke("40,208 40,170 70,208 70,170", 14900);
    pictureLater("n on the list", 16300);
    ask(130, 100, 16900);
    pictureLater("after the list", 17700);
    ask(14, 175, 18300);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                 sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
