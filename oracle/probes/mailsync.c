/*
 * Mail's Preferences and HotSync Options: from Options, Preferences; the
 * host taps its signature and types Bob, pictured; OK; Options' HotSync
 * Options, Filter, pictured; Truncate, pictured; then Applications,
 * which stops it (oracle/host/record.lua). MailDB after: its records' attributes and IDs, each by size and CRC
 * but its last byte, the ROM's welcome among them. Screens by hash only.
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

static void records(const Char *when)
{
    DmOpenRef db = DmOpenDatabaseByTypeCreator('DATA', 'mail', dmModeReadOnly);
    UInt16 count, i, attr;
    UInt32 unique, size, modifications = 0;
    LocalID id;
    UInt16 card;
    MemHandle h;
    Char args[32], *p;
    UInt8 *bytes;

    probeNote(when);
    number("opened", when, db != 0);
    if (!db)
        return;
    DmOpenDatabaseInfo(db, &id, 0, 0, &card, 0);
    DmDatabaseInfo(card, id, 0, 0, 0, 0, 0, 0, &modifications, 0, 0, 0, 0);
    number("modifications", when, (Int32)modifications);
    count = DmNumRecords(db);
    number("records", when, count);
    for (i = 0; i < count; i++) {
        StrCopy(args, "record ");
        probeNumber(args + 7, i);
        attr = 0;
        unique = 0;
        DmRecordInfo(db, i, &attr, &unique, 0);
        number("attributes", args, attr);
        /* Only the low twelve bits: the rest is the system's, and
         * differs between the ROMs (case:datamgr). */
        number("unique", args, (Int32)(unique & 0xFFF));
        h = DmQueryRecord(db, i);
        if (!h)
            continue;
        size = MemHandleSize(h);
        bytes = MemHandleLock(h);
        /* By size and CRC, but for the last byte, which Mail never
         * writes: what memory held before, 0x55 and 0 on the reference,
         * nothing a program is told. */
        p = probeNumber(probeResult, (Int32)size);
        *p++ = ' ';
        probeNumber(p, size ? (Int32)crc32(bytes, (UInt16)(size - 1)) : 0);
        probe("hashed", args, probeResult);
        MemHandleUnlock(h);
    }
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID app;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    app = DmFindDatabase(0, "Mail");
    if (!app) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    ask(14, 206, 2000);
    ask(75, 5, 3000);
    ask(60, 31, 4000);
    ask(100, 80, 5000);
    probe("key", "type Bob after 5500", "0");
    pictureLater("signed", 6500);
    ask(23, 147, 7000);
    ask(14, 206, 8000);
    ask(75, 5, 9000);
    ask(60, 41, 10000);
    ask(94, 47, 11000);
    pictureLater("filter", 12000);
    ask(111, 146, 12500);
    pictureLater("truncate", 13500);
    ask(14, 175, 14000);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    records("after");


    probeEnd();
    return 0;
}
