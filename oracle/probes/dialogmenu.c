/*
 * A dialog's menu and the program's: Calculator launched, the host taps
 * Find and Menu, its Edit menu, pictured; writes the command stroke, which
 * closes it, pictured; taps Menu again, then outside it, then Cancel, and
 * Menu, Calculator's own, pictured; and Applications, which stops it
 * (oracle/host/record.lua). Screens by hash only.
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

static void stroke(const Char *points, Int32 after)
{
    Char args[80];

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("pen", args, "1000");
}

/* Memo Pad's preferences keep a record's unique ID at 14: its low twelve
 * bits only, as above. Bytes 9 and 13 are padding after a byte, which
 * Memo Pad leaves as its stack was -- what the system's own calls left
 * there, not anything a program is told -- so they are not recorded. */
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

    memo = DmFindDatabase(0, "Calculator");
    if (!memo) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    ask(146, 206, 1500);
    ask(14, 206, 2700);
    pictureLater("edit", 3650);
    stroke("40,205 70,175", 4200);
    pictureLater("command", 6050);
    ask(14, 206, 6600);
    ask(140, 60, 7600);
    ask(66, 148, 8600);
    ask(14, 206, 9600);
    pictureLater("own", 10600);
    ask(14, 175, 11200);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");


    probeEnd();
    return 0;
}
