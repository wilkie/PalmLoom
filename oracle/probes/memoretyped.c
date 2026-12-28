/*
 * Memo Pad's scroll bar as a character is written over a selection: the
 * first memo opened, its first line tapped, a linefeed written, a drag over
 * part of a line, pictured, an i written over it, pictured, another drag and
 * an n, pictured; then Applications. Screens by hash only.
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

    app = DmFindDatabase(0, "Memo Pad");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(60, 23, 1500);
    ask(50, 23, 2700);
    stroke("50,172 50,208", 3400);
    stroke("64,172 36,208", 4900);
    pictureLater("linefeed", 6400);
    stroke("28,34 34,34 40,34", 7000);
    pictureLater("selected", 8700);
    stroke("50,172 50,208", 9300);
    pictureLater("i", 10800);
    stroke("28,67 60,67 90,67", 11400);
    stroke("40,208 40,170 70,208 70,170", 13100);
    pictureLater("n", 14600);
    ask(14, 175, 15200);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                 sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
