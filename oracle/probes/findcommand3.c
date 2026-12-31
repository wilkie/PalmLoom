/*
 * After findcommand2, the keys that are no letters after the command stroke
 * in Find: Memo Pad launched, the host taps the silkscreen's Find and types
 * "ab"; writes the command stroke, then return, pictured; the command
 * stroke, then the stroke to the field before, pictured; the command stroke
 * twice, pictured, and the letter i, pictured; and return and the stroke
 * to the field before with no command stroke before them, each pictured;
 * Cancel, twice, and Applications, which stops Memo Pad. Screens by hash
 * only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

#define PREVIOUS "50,172 50,206 54,172"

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

    ask(146, 206, 2000);
    probe("key", "type ab after 2500", "0");
    stroke("40,205 70,175", 3500);
    stroke("64,172 36,208", 4700);
    pictureLater("return", 6300);
    stroke("40,205 70,175", 6600);
    stroke(PREVIOUS, 7800);
    pictureLater("previous", 9400);
    stroke("40,205 70,175", 9700);
    stroke("40,205 70,175", 10900);
    pictureLater("command twice", 12500);
    stroke("50,172 50,208", 12800);
    pictureLater("letter", 14400);
    stroke("64,172 36,208", 14700);
    pictureLater("return alone", 16300);
    stroke(PREVIOUS, 16600);
    pictureLater("previous alone", 18200);
    ask(68, 146, 18500);
    ask(68, 146, 19500);
    pictureLater("cancel", 20500);
    ask(14, 175, 21000);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    picture("after");
    database("MemoDB");

    probeEnd();
    return 0;
}
