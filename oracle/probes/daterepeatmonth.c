/*
 * Daily, yearly and monthly repeats in the Date Book's Change Repeat
 * dialog, the ROM's: "Lunch" typed into its day view, keys queued before
 * it is launched, which makes an appointment of no time; the host taps
 * Details..., then the Repeat trigger; Day, every day, pictured; Year,
 * January 1st every year, pictured; Month, the 1st of every month, and
 * Repeat by Day, the 1st Thursday of every month, pictured; types 2 into
 * Every after its 1, the 1st Thursday of every 12th month, pictured; OK,
 * Event Details' Repeat Monthly, pictured; OK, the day view, pictured;
 * then Applications, which stops it (oracle/host/record.lua). Pictured
 * when the Every field's blinking insertion point is off. DatebookDB
 * after, the record's repeat in its bytes. Screens by hash only.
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
        p = probeResult;
        for (k = 0; k < size && k < 100; k++) {
            /* The flags' low byte is reserved, and the Date Book leaves
               in it what its stack had: not the OS's, not recorded; so
               are the repeat's two reserved bytes, after its type and
               after its start of week, the flags saying it repeats. */
            if (k == 7 || ((bytes[6] & 0x20) && (k == 9 || k == 15))) {
                *p++ = '-';
                *p++ = '-';
                continue;
            }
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
    LocalID datebook;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("find");
    database("Date Book");
    datebook = DmFindDatabase(0, "Date Book");
    if (!datebook) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    {
        const Char *c;
        for (c = "Lunch"; *c; c++)
            EvtEnqueueKey(*c, 0, 0);
    }
    ask(81, 152, 2000);
    pictureLater("details", 3000);
    ask(70, 110, 3250);
    pictureLater("repeat", 4250);
    ask(45, 27, 4750);
    pictureLater("day", 5750);
    ask(138, 27, 6250);
    pictureLater("year", 6840);
    ask(107, 27, 7800);
    ask(82, 80, 8500);
    pictureLater("byday", 9000);
    probe("key", "type 2 after 10000", "0");
    pictureLater("every", 11000);
    ask(20, 147, 11500);
    pictureLater("ok", 12500);
    ask(20, 147, 13000);
    pictureLater("saved", 14000);
    ask(14, 175, 14500);
    err = SysAppLaunch(0, datebook, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    database("DatebookDB");
    records("DatebookDB");

    probeEnd();
    return 0;
}
