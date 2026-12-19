/*
 * The command stroke in a dialog with a field, and Find's OK with nothing
 * typed: Memo Pad launched, the host taps the silkscreen's Find; writes
 * the command stroke, pictured; N, a menu shortcut of Memo's, pictured;
 * the command stroke again, pictured, and left 2.3 seconds, pictured;
 * i, pictured; the backspace stroke, which empties the field, pictured;
 * OK, pictured; Cancel, Memo Pad's list pictured; and Applications,
 * which stops Memo Pad. MemoDB after. Screens by hash only.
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

    ask(146, 206, 2000);
    pictureLater("find", 3000);
    stroke("40,205 70,175", 3500);
    pictureLater("command", 4800);
    stroke("40,208 40,170 70,208 70,170", 5000);
    pictureLater("commandn", 6300);
    stroke("40,205 70,175", 6600);
    pictureLater("command2", 7900);
    pictureLater("timeout", 9900);
    stroke("50,172 50,208", 10700);
    pictureLater("i", 12550);
    stroke("70,190 30,190", 12800);
    pictureLater("empty", 14550);
    ask(20, 146, 14900);
    pictureLater("ok", 16000);
    ask(68, 146, 16500);
    pictureLater("cancelled", 17800);
    ask(14, 175, 18500);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    picture("after");
    database("MemoDB");

    probeEnd();
    return 0;
}
