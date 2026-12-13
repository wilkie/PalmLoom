/*
 * The Address Book's record view paged, the ROM's: launched on its list,
 * the host taps its first row, Palm III Accessories, its view pictured;
 * presses the scroll button down, pictured, the note's last lines; down
 * again, pictured, the next address, Technical Support, from its top;
 * up, pictured, the one before again from its top; and taps
 * Applications, which stops it (oracle/host/record.lua). AddressDB
 * after. Screens by hash only.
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
        number("size", args, (Int32)size);
        number("hash", args, (Int32)crc32(bytes, (UInt16)size));
        /* The Address Book's own two, the ROM's, are hundreds of bytes,
           and only their size and hash are recorded; the typed one's
           bytes are the probe's. */
        if (size < 60) {
            Char *p = probeResult;
            UInt32 k;
            for (k = 0; k < size; k++) {
                *p++ = "0123456789ABCDEF"[bytes[k] >> 4];
                *p++ = "0123456789ABCDEF"[bytes[k] & 15];
            }
            *p = 0;
            probe("bytes", args, probeResult);
        }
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
    ask(30, 24, 2000);
    pictureLater("view", 3500);
    probe("button", "press down after 4000", "200");
    pictureLater("down", 5500);
    probe("button", "press down after 6000", "200");
    pictureLater("down2", 7500);
    probe("button", "press up after 8000", "200");
    pictureLater("up", 9500);
    ask(14, 175, 10000);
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
