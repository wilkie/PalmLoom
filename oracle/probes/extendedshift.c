/*
 * The state indicator of Graffiti's extended shift, and of the punctuation
 * shift tapped in one half of the writing area and then the other: Memo
 * Pad launched, the host opens its first memo and writes the extended
 * shift's stroke, pictured, and a c, pictured; the stroke again, a tap in
 * the memo's text, pictured, and an i, pictured; the stroke twice,
 * pictured; taps among the letters, pictured, among the numbers, pictured,
 * and there again, pictured; the stroke and a tap among the letters,
 * pictured; and Applications, which stops Memo Pad. The taps are clear of the
 * insertion point's turns, a tick either way of which is not told apart.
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

static void database(const Char *name)
{
    LocalID id = DmFindDatabase(0, name);
    UInt16 records = 0;

    if (id) {
        DmOpenRef db = DmOpenDatabase(0, id, dmModeReadOnly);
        if (db) {
            records = DmNumRecords(db);
            DmCloseDatabase(db);
        }
    }
    number("records", name, id ? records : -1);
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

    database("MemoDB");
    memo = DmFindDatabase(0, "Memo Pad");
    if (!memo) {
        probeEnd();
        return 0;
    }

    ask(60, 23, 1500);
    stroke("36,172 64,208", 2500);
    pictureLater("extended", 3700);
    stroke("65,175 45,173 37,190 45,206 65,206", 4200);
    pictureLater("extended c", 5500);
    stroke("36,172 64,208", 6000);
    ask(60, 60, 7500);
    pictureLater("text tapped", 8200);
    stroke("50,172 50,208", 8700);
    pictureLater("i", 10000);
    stroke("36,172 64,208", 10500);
    stroke("36,172 64,208", 12000);
    pictureLater("twice", 13200);
    stroke("50,172 50,208", 13700);
    pictureLater("i after", 15000);
    ask(50, 190, 15500);
    pictureLater("letters", 16200);
    ask(110, 190, 16850);
    pictureLater("numbers", 17550);
    ask(110, 190, 17950);
    pictureLater("numbers again", 18800);
    stroke("36,172 64,208", 19100);
    ask(50, 190, 20700);
    pictureLater("extended tapped", 21550);
    ask(50, 190, 22000);
    pictureLater("and again", 22550);
    ask(14, 175, 23000);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    picture("after");
    database("MemoDB");

    probeEnd();
    return 0;
}
