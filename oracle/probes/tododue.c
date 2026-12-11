/*
 * A to-do's due date and category in the To Do List, the ROM's: launched;
 * the host taps its one to-do's description, then Details...; the Due
 * Date popup, pictured; Tomorrow, pictured; OK, pictured; Show...,
 * pictured; Show Due Dates and Show Categories, pictured; OK, the date and
 * category in the list, pictured; the category, its popup, pictured;
 * Personal, pictured; the date, its popup, pictured; Choose date...: the
 * System's Due Date, pictured; the 15th, pictured; then Applications,
 * which stops it (oracle/host/record.lua). Pictured only where no field
 * has the blinking insertion point. ToDoDB after: the to-do by size and
 * hash, its date and priority. Screens by hash only.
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

static void database(const Char *name)
{
    LocalID id = DmFindDatabase(0, name);
    UInt32 type = 0, creator = 0;
    UInt16 attributes = 0;

    number("found", name, id != 0);
    if (!id)
        return;
    DmDatabaseInfo(0, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, &type, &creator);
    number("type", name, (Int32)type);
    number("creator", name, (Int32)creator);
    number("attributes", name, attributes);
}

static void records(const Char *name)
{
    LocalID id = DmFindDatabase(0, name);
    DmOpenRef db;
    UInt16 i, n, attr;
    UInt32 size, k;
    MemHandle h;
    UInt8 *bytes;
    Char args[16], *p;

    if (!id)
        return;
    db = DmOpenDatabase(0, id, dmModeReadOnly);
    if (!db)
        return;
    n = DmNumRecords(db);
    number("records", name, n);
    for (i = 0; i < n; i++) {
        StrCopy(args, "record ");
        probeNumber(args + 7, i);
        DmRecordInfo(db, i, &attr, 0, 0);
        number("attr", args, attr);
        h = DmQueryRecord(db, i);
        if (!h)
            continue;
        size = MemHandleSize(h);
        bytes = MemHandleLock(h);
        /* The first is To Do's own, the ROM's: by its size and hash. */
        if (i == 0) {
            number("size", args, (Int32)size);
            number("hash", args, (Int32)crc32(bytes, (UInt16)size));
            number("head", args, ((Int32)bytes[0] << 16) | ((Int32)bytes[1] << 8) | bytes[2]);
            MemHandleUnlock(h);
            continue;
        }
        p = probeResult;
        for (k = 0; k < size && k < 100; k++) {
            *p++ = "0123456789ABCDEF"[bytes[k] >> 4];
            *p++ = "0123456789ABCDEF"[bytes[k] & 15];
        }
        *p = 0;
        MemHandleUnlock(h);
        probe("bytes", args, probeResult);
    }
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID todo;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("find");
    database("To Do List");
    todo = DmFindDatabase(0, "To Do List");
    if (!todo) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    ask(60, 23, 1500);
    ask(54, 152, 2250);
    pictureLater("details", 3250);
    ask(80, 110, 3500);
    pictureLater("due", 4500);
    ask(75, 120, 5000);
    pictureLater("tomorrow", 6000);
    ask(19, 146, 6500);
    pictureLater("listed", 7500);
    ask(100, 152, 8000);
    pictureLater("show", 9000);
    ask(13, 97, 9500);
    ask(13, 125, 10000);
    pictureLater("checked", 10750);
    ask(20, 146, 11000);
    pictureLater("shown", 12000);
    ask(140, 23, 12500);
    pictureLater("catpop", 13500);
    ask(110, 34, 14000);
    pictureLater("personal", 15000);
    ask(118, 23, 15500);
    pictureLater("datepop", 16500);
    ask(140, 67, 17000);
    pictureLater("choose", 18000);
    ask(99, 100, 18500);
    pictureLater("chosen", 19500);
    ask(14, 175, 20000);
    err = SysAppLaunch(0, todo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    database("ToDoDB");
    records("ToDoDB");

    probeEnd();
    return 0;
}
