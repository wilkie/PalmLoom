/*
 * The Address Book's Select Business Card, the ROM's: the host taps New,
 * types "Smith" into the last name's field, keys queued while it waits
 * (oracle/host/record.lua); then Menu, which opens on Record, pictured;
 * Select Business Card..., its alert pictured; Yes, the edit view
 * pictured, the card's icon in its title and Graffiti's shift gone;
 * Done, the list pictured; and Applications, which stops it. AddressDB
 * after: the ROM's own records by size and hash, the typed one's
 * attributes. Screens by hash only.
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
        if (size >= 60)
            number("hash", args, (Int32)crc32(bytes, (UInt16)size));
        /* The Address Book's own two, the ROM's, are hundreds of bytes,
           and only their size and hash are recorded; the typed one's
           bytes are the probe's. */
        if (size < 60) {
            Char *p = probeResult;
            UInt32 k;
            /* But the first, the reserved byte of the address's options:
               whatever was in the Address Book's memory. */
            for (k = 1; k < size; k++) {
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
    ask(108, 152, 2000);
    probe("key", "type Smith after 3000", "0");
    ask(14, 206, 4000);
    pictureLater("menu", 5000);
    ask(60, 68, 5500);
    pictureLater("card", 6500);
    ask(25, 146, 7000);
    pictureLater("yes", 8000);
    ask(15, 152, 8500);
    pictureLater("list", 9500);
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
