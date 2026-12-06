/*
 * To Do's Show dialog and About, the ROM's: launched on its list, the
 * host taps Show..., checks Show Only Due Items, opens the Sort by popup
 * and chooses its second order, picturing each; taps OK, which sorts the
 * records again with To Do's own comparator (DmInsertionSort), and
 * pictures the list; then Menu, Options and About To Do, pictured, its OK
 * tapped and pictured; and taps Applications, which stops it
 * (oracle/host/record.lua). ToDoDB after.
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
            /* Its date and its priority, whose high bit says done. */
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

static void preferences(void)
{
    UInt8 buffer[64];
    UInt16 size = sizeof buffer;
    Int16 version;

    MemSet(buffer, sizeof buffer, 0xAA);
    version = PrefGetAppPreferences('todo', 0, buffer, &size, true);
    number("todo", "saved", version);
    number("todo size", "saved", size);
    if (version != noPreferenceFound) {
        /* Byte 13 is padding after a byte, which To Do leaves as its
           stack was, as Memo Pad does its own: not recorded. */
        if (size >= 14)
            buffer[13] = 0;
        probeHex(probeResult, buffer, size < 64 ? size : 64);
        probe("todo bytes", "saved", probeResult);
    }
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
    ask(100, 152, 1500);
    ask(12, 98, 3000);
    pictureLater("checked", 4500);
    ask(60, 25, 5000);
    pictureLater("sort", 6500);
    ask(60, 48, 7000);
    pictureLater("sorted", 8500);
    ask(22, 147, 9000);
    pictureLater("ok", 10500);
    ask(14, 206, 11000);
    ask(80, 6, 12500);
    ask(90, 41, 14000);
    pictureLater("about", 15500);
    ask(80, 147, 16000);
    pictureLater("aboutok", 17500);
    ask(14, 175, 18000);
    err = SysAppLaunch(0, todo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    database("ToDoDB");
    records("ToDoDB");
    preferences();

    probeEnd();
    return 0;
}
