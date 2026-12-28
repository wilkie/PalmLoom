/*
 * Graffiti's extended shift, written among the letters, and a tap among the
 * numbers: Memo Pad launched, the host opens its first memo and writes the
 * shift's stroke, taps among the numbers, pictured, and there again,
 * pictured; the stroke, the tap and an i, pictured; the stroke, the tap and
 * two among the letters, each pictured; the stroke, a tap among the letters
 * and one among the numbers, pictured; and Applications, which stops Memo
 * Pad. The memo after. Screens by hash only.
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
    ask(120, 190, 4000);
    pictureLater("numbers tapped", 4700);
    ask(120, 190, 5100);
    pictureLater("and again", 5900);
    stroke("36,172 64,208", 6300);
    ask(120, 190, 7800);
    stroke("50,172 50,208", 8500);
    pictureLater("an i after", 9800);
    stroke("36,172 64,208", 10200);
    ask(120, 190, 11700);
    ask(50, 190, 12400);
    pictureLater("letters after", 13200);
    ask(50, 190, 13600);
    pictureLater("letters again", 14400);
    stroke("36,172 64,208", 14800);
    ask(50, 190, 16300);
    ask(120, 190, 17000);
    pictureLater("numbers after a bullet", 17800);
    ask(14, 175, 18600);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    picture("after");
    database("MemoDB");

    probeEnd();
    return 0;
}
