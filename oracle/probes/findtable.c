/*
 * Find over the Address Book's edit view, whose focus is its table: the
 * Address Book launched; Find from its list, "Memo" typed, OK, the
 * results cancelled, so that the word is kept. New, "Smith" typed into
 * the last name; Find, the dialog given the word kept, pictured; Cancel.
 * Menu, pictured; Edit, pictured; Select All, the name chosen, pictured;
 * Find, the dialog given the name, pictured; Cancel, pictured; and
 * Applications, which stops the Address Book. AddressDB after: each
 * record's attributes and size, the ROM's two by hash, the typed one's
 * bytes but its first. Screens by hash only.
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
        /* The Address Book's own two, the ROM's, are hundreds of bytes,
           and only their size and hash are recorded; the typed one's
           bytes are the probe's, but for its first: the reserved byte of
           its options, whatever was in the Address Book's memory. */
        if (size >= 60)
            number("hash", args, (Int32)crc32(bytes, (UInt16)size));
        if (size < 60) {
            Char *p = probeResult;
            UInt32 k;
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
    ask(146, 206, 2000);
    probe("key", "type Memo after 3000", "0");
    ask(20, 146, 4500);
    ask(25, 147, 8000);
    ask(108, 152, 9000);
    probe("key", "type Smith after 10000", "0");
    ask(146, 206, 11500);
    pictureLater("find1", 12500);
    ask(68, 146, 13000);
    pictureLater("back", 13800);
    ask(14, 206, 14000);
    pictureLater("menu", 15000);
    ask(58, 5, 15500);
    pictureLater("edit menu", 16500);
    ask(70, 64, 17000);
    pictureLater("all", 18000);
    ask(146, 206, 18500);
    pictureLater("find2", 19500);
    ask(68, 146, 20000);
    pictureLater("back2", 21000);
    ask(14, 175, 22000);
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
