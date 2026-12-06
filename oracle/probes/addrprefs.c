/*
 * The Address Book's Options dialogs, the ROM's: launched on its list,
 * the host opens Font from the Options menu, taps its third font and OK;
 * opens Preferences, pictured, checks its checkbox, chooses the second
 * sort order and taps OK, which sorts AddressDB again (DmQuickSort);
 * opens Rename Custom Fields, pictured, taps its first field and OK; each
 * step pictured a second after its tap; and taps Applications, which
 * stops it (oracle/host/record.lua). AddressDB after.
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
    UInt32 size;
    MemHandle h;
    UInt8 *bytes;
    Char args[16];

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
        /* The Address Book's own, the ROM's: by size and hash. */
        number("size", args, (Int32)size);
        number("hash", args, (Int32)crc32(bytes, (UInt16)size));
        MemHandleUnlock(h);
    }
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID address;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("find");
    database("Address Book");
    address = DmFindDatabase(0, "Address Book");
    if (!address) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    ask(14, 206, 1500);
    ask(95, 7, 3500);
    ask(100, 19, 5500);
    ask(95, 122, 7500);
    pictureLater("font", 8500);
    ask(22, 147, 9500);
    pictureLater("bold", 10500);
    ask(14, 206, 11500);
    ask(95, 7, 13500);
    ask(100, 30, 15500);
    pictureLater("prefs", 16500);
    ask(12, 74, 17500);
    pictureLater("checked", 18500);
    ask(80, 124, 19500);
    pictureLater("sort", 20500);
    ask(22, 147, 21500);
    pictureLater("sorted", 22500);
    ask(14, 206, 23500);
    ask(95, 7, 25500);
    ask(100, 41, 27500);
    pictureLater("rename", 28500);
    ask(100, 72, 29500);
    pictureLater("focused", 30500);
    ask(10, 147, 31500);
    pictureLater("renamed", 32500);
    ask(14, 175, 33500);
    err = SysAppLaunch(0, address, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    database("AddressDB");
    records("AddressDB");

    probeEnd();
    return 0;
}
