/*
 * Graffiti's shift after a backspace: Memo Pad launched, the host taps New
 * and writes an i, a capital, and a backspace, the memo empty, pictured;
 * types "Abc. " and writes an i and a backspace, back to the sentence's
 * space, pictured; an i and two backspaces, the second, under the shift,
 * only taking that away, pictured; a backspace, the space's, a linefeed, an
 * i and a backspace, back to the line's start after a sentence, pictured;
 * and Applications, which stops it (oracle/host/record.lua). Screens by
 * hash only.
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

    memo = DmFindDatabase(0, "Memo Pad");
    if (!memo) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    ask(20, 153, 1500);
    stroke("50,172 50,208", 2500);
    stroke("65,190 35,190", 3800);
    pictureLater("empty", 5650);
    probe("key", "type Abc.  after 6200", "0");
    stroke("50,172 50,208", 7000);
    stroke("65,190 35,190", 8300);
    pictureLater("space", 10150);
    stroke("50,172 50,208", 10700);
    stroke("65,190 35,190", 12000);
    stroke("65,190 35,190", 13300);
    pictureLater("shifted", 15150);
    stroke("65,190 35,190", 15700);
    stroke("58,180 44,200", 17000);
    stroke("50,172 50,208", 18300);
    stroke("65,190 35,190", 19600);
    pictureLater("line", 21450);
    ask(14, 175, 22000);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");


    probeEnd();
    return 0;
}
