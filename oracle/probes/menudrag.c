/*
 * The pen followed over an open menu, and Menu with it open: Memo Pad
 * launched, the host taps New and writes an i, then taps Menu twice,
 * pictured; opens the menu and drags off its first item to the right,
 * pictured; from the Edit title down to its separator, pictured; from an
 * item up to the Options title, pictured; from there past the bar's titles
 * and back to Edit, pictured; from Edit down to Select All, pictured; and
 * Menu and a tap on Record's title, pictured; and a drag from there along
 * the bar to Options and down to its last item, About, pictured; and
 * Applications, which stops it (oracle/host/record.lua).
 * Screens by hash only.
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
    ask(14, 200, 4400);
    ask(14, 206, 5400);
    pictureLater("key", 6250);
    ask(14, 200, 6800);
    stroke("30,20 60,40 140,40", 7800);
    pictureLater("off", 9600);
    stroke("60,7 60,40 60,71", 10200);
    pictureLater("separator", 12000);
    stroke("70,50 85,30 95,7", 12600);
    pictureLater("up", 14400);
    stroke("95,7 140,7 60,7", 15000);
    pictureLater("bar", 16800);
    stroke("60,7 60,30 60,62", 17400);
    pictureLater("item", 19250);
    ask(14, 200, 19800);
    ask(25, 7, 20800);
    pictureLater("title", 21600);
    stroke("25,7 95,7 150,60", 22200);
    pictureLater("about", 24000);
    ask(14, 175, 24600);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");


    probeEnd();
    return 0;
}
