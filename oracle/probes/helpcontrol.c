/*
 * Characters that move or erase, written while Graffiti Help is open: in
 * Security, the host taps Find, Menu and Graffiti Help, and its down arrow,
 * pictured; writes the stroke of the character after, pictured; that of
 * the one before, pictured; a backspace, pictured; a return, pictured;
 * taps Done, pictured; and Applications, which stops it.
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
    app = DmFindDatabase(0, "Security");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(147, 206, 2000);
    ask(14, 206, 3200);
    ask(60, 90, 4400);
    ask(152, 152, 6200);
    pictureLater("page", 7400);
    stroke("35,190 65,190 35,190", 8000);
    pictureLater("after it", 9700);
    stroke("65,190 35,190 65,190", 10300);
    pictureLater("before it", 12000);
    stroke("65,190 35,190", 12600);
    pictureLater("backspace", 14200);
    stroke("64,172 36,208", 14800);
    pictureLater("return", 16400);
    ask(25, 150, 17000);
    pictureLater("done", 18200);
    ask(14, 175, 18800);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
