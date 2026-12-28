/*
 * A tap in a field that has the focus already, Graffiti's shift on: in the
 * Address List the host taps New, the last name's field empty and the
 * shift up by itself, pictured; taps that field again, pictured, and
 * writes an i, pictured; writes the shift's stroke twice, caps lock,
 * pictured; taps the field again, pictured, and writes an i, pictured;
 * and Applications, which stops it. Screens by hash only.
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

static void stroke(const Char *points, Int32 after)
{
    Char args[80];

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("pen", args, "1000");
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
    ask(100, 152, 1500);
    pictureLater("new", 2700);
    ask(100, 25, 3200);
    pictureLater("tapped", 4100);
    stroke("50,172 50,208", 4900);
    pictureLater("small", 6400);
    stroke("50,208 50,172", 6900);
    stroke("50,208 50,172", 8400);
    pictureLater("caps", 9900);
    ask(140, 25, 10400);
    pictureLater("tapped again", 11600);
    stroke("50,172 50,208", 12100);
    pictureLater("small again", 13600);
    ask(14, 175, 14100);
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
