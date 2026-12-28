/*
 * The shift's arrow left on the display by a stroke written with the menu
 * open, and when it goes: in Date Book, the host taps an empty line,
 * pictured; opens the menu and writes a 0, pictured; and an i, in the other
 * half, pictured. On another line it opens the menu and writes an i,
 * pictured; an l, in the same half, pictured; and a 0, pictured; and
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
    app = DmFindDatabase(0, "Date Book");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(80, 36, 1500);
    pictureLater("arrow", 2700);
    ask(9, 206, 3200);
    stroke("113,173 106,175 101,182 100,190 101,198 106,205 113,207 120,205 125,198 126,190 125,182 120,175 113,173", 4300);
    pictureLater("zero", 6300);
    stroke("50,172 50,208", 6900);
    pictureLater("i", 8400);
    ask(80, 80, 9000);
    pictureLater("line", 10100);
    ask(9, 206, 10600);
    stroke("50,172 50,208", 11700);
    pictureLater("menu i", 13200);
    stroke("38,172 38,208 65,208", 13800);
    pictureLater("l", 15500);
    stroke("113,173 106,175 101,182 100,190 101,198 106,205 113,207 120,205 125,198 126,190 125,182 120,175 113,173", 16100);
    pictureLater("last", 18100);
    ask(14, 175, 18700);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
