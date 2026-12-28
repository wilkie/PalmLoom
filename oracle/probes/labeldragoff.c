/*
 * A phone label of the Address Book's edit form, a table's popup, pressed
 * and dragged off: in the Address Book, the host opens the first record
 * and Edit; drags from the label Other out to the text beside it, pictured
 * as it is held and after; from it up to the label above, pictured; and
 * within it, which opens its list, pictured; taps away from the list,
 * pictured; and Applications, which stops it.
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
    app = DmFindDatabase(0, "Address Book");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(40, 32, 1500);
    ask(60, 151, 3000);
    pictureLater("edit", 4300);
    stroke("30,114 70,112 109,110", 5000);
    pictureLater("held", 5100);
    pictureLater("off", 7000);
    stroke("30,114 30,108 30,97", 7600);
    pictureLater("above", 9600);
    stroke("30,114 28,115 26,114", 10200);
    pictureLater("within", 12200);
    ask(120, 130, 12800);
    pictureLater("away", 14000);
    ask(14, 175, 14600);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
