/*
 * A new message in Mail kept as a draft: the host taps New, types bob for
 * To, pictured; taps Subj and types Hi, Body and types See you, pictured
 * while the blinking insertion point is off; the To label, its own view,
 * pictured; Lookup, which finds no bob, pictured while the insertion
 * point is off; Done, pictured; Cancel,
 * the Save Draft alert, pictured; Yes, the inbox, pictured; the folder
 * popup, pictured; Draft, pictured; the draft, pictured; Edit, the
 * message's form again, pictured; then Applications, which stops it
 * (oracle/host/record.lua). Screens by hash only.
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
    ask(15, 152, 2000);
    probe("key", "type bob after 2500", "0");
    pictureLater("to", 3500);
    ask(100, 45, 4000);
    probe("key", "type Hi after 4500", "0");
    ask(100, 57, 5500);
    probe("key", "type See you after 6000", "0");
    pictureLater("typed", 7230);
    ask(20, 23, 8000);
    pictureLater("tolabel", 9000);
    ask(78, 152, 9500);
    pictureLater("lookup", 10270);
    ask(15, 152, 11000);
    pictureLater("done", 12000);
    ask(45, 152, 12500);
    pictureLater("cancel", 13500);
    ask(20, 147, 14000);
    pictureLater("saved", 15000);
    ask(130, 5, 15500);
    pictureLater("folders", 16500);
    ask(135, 50, 17000);
    pictureLater("draft", 18000);
    ask(60, 23, 18500);
    pictureLater("reopened", 19500);
    ask(55, 152, 20000);
    pictureLater("edit", 21000);
    ask(14, 175, 21500);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    records("after");


    probeEnd();
    return 0;
}
