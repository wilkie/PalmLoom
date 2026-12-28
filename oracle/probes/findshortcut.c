/*
 * Shortcuts of Find's dialog's menu written over it: Memo Pad launched,
 * the host taps the silkscreen's Find, types ab, writes the command stroke
 * and an s, Select All, pictured at once and later; the command stroke and
 * a c, Copy, pictured at once and later; the command stroke and a p, Paste,
 * pictured; and Applications, which stops Memo Pad. Screens by hash only.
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

    ask(146, 206, 1500);
    probe("key", "type ab after 2500", "0");
    stroke("40,205 70,175", 3500);
    stroke("64,174 40,175 38,186 62,194 60,206 36,207", 5000);
    pictureLater("select all", 6300);
    pictureLater("select all later", 9500);
    stroke("40,205 70,175", 10000);
    stroke("65,175 45,173 37,190 45,206 65,206", 11500);
    pictureLater("copy", 12800);
    pictureLater("copy later", 16000);
    stroke("40,205 70,175", 16500);
    stroke("38,208 38,172 60,180 38,190", 18000);
    pictureLater("paste", 19300);
    ask(14, 175, 20000);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    picture("after");
    database("MemoDB");

    probeEnd();
    return 0;
}
