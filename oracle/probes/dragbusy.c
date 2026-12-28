/*
 * The pen put down and dragged while the program is busy: in the Address
 * Book, a record opened; a drag over its view, which opens it to be
 * edited; and as it opens, a drag from a field's text down out of it,
 * pictured; a character written over what it selects, pictured; and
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
    app = DmFindDatabase(0, "Address Book");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(40, 32, 1500);
    pictureLater("view", 2600);
    stroke("12,22 32,74 53,127", 3100);
    stroke("120,64 65,84 10,105", 4600);
    pictureLater("dragged", 6400);
    stroke("38,172 38,208", 7000);
    pictureLater("written", 8700);
    ask(14, 175, 9300);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
