/*
 * The scroll button in the Date Book: launched on its day view, January
 * 1st, 1998, pictured; the host presses the scroll button down,
 * pictured, and up, pictured; taps the week view, pictured, presses
 * down, pictured; taps the month view, pictured, presses down, pictured;
 * then Applications, which stops it (oracle/host/record.lua). Each press
 * is two keys (case:buttonpress), each a day, a week or a month. Screens
 * by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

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

static void button(const Char *which, Int32 after)
{
    Char args[40];

    StrCopy(args, "press ");
    StrCat(args, which);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("button", args, "50");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID memo;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    memo = DmFindDatabase(0, "Date Book");
    if (!memo) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    pictureLater("launch", 2000);
    button("down", 2500);
    pictureLater("down", 3500);
    button("up", 4000);
    pictureLater("up", 5000);
    ask(15, 152, 5500);
    pictureLater("week", 6500);
    button("down", 7000);
    pictureLater("weekdown", 8000);
    ask(25, 152, 8500);
    pictureLater("month", 9500);
    button("down", 10000);
    pictureLater("monthdown", 11000);
    ask(14, 175, 11500);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    probeEnd();
    return 0;
}
