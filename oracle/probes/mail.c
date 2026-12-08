/*
 * Mail: launched, pictured; the host taps the welcome message, pictured;
 * its scroll bar's arrow down, pictured; the full header's button,
 * pictured; Done, pictured; New, pictured; types bob for To, pictured;
 * taps Subj and types Hi, taps Body and types Hello, pictured; Send,
 * pictured; then Applications, which stops it (oracle/host/record.lua).
 * MailDB after: its records' attributes and IDs, each by size and CRC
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
    pictureLater("launch", 2000);
    ask(60, 23, 2500);
    pictureLater("message", 3500);
    ask(156, 135, 4000);
    pictureLater("scrolled", 5000);
    ask(152, 6, 5500);
    pictureLater("full", 6500);
    ask(16, 152, 7000);
    pictureLater("inbox", 8000);
    ask(15, 152, 8500);
    pictureLater("new", 9500);
    probe("key", "type bob after 10000", "0");
    pictureLater("to", 11000);
    ask(80, 45, 11500);
    probe("key", "type Hi after 12000", "0");
    ask(80, 57, 13000);
    probe("key", "type Hello after 13500", "0");
    pictureLater("body", 14500);
    ask(15, 152, 15000);
    pictureLater("sent", 16000);
    ask(14, 175, 16500);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    records("after");


    probeEnd();
    return 0;
}
