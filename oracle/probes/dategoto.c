/*
 * The Date Book's Go To, SelectDay's dialog, the ROM's: from the week
 * view, the dialog pictured, February's push button, the later year's
 * arrow held 600 ms, a day tapped, which shows its week; This Week; days
 * tapped in three rows. From the day view, the dialog pictured and days
 * tapped, one where no day is, then Today. Then days tapped from the week
 * view, each read in the day view after. The host taps and pictures
 * (oracle/host/record.lua); Applications stops it. DatebookDB after.
 * Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void hold(Int16 x, Int16 y, Int32 after, Int32 ms)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    StrCopy(p, " after ");
    probeNumber(p + 7, after);
    probeNumber(probeResult, ms);
    probe("pen", args, probeResult);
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
               in it what its stack had: not the OS's, not recorded. */
            if (k == 7) {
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
    ask(16, 152, 1500);
    ask(52, 152, 3000);
    pictureLater("goto", 4500);
    ask(45, 39, 5000);
    pictureLater("feb", 6500);
    hold(101, 23, 7000, 600);
    pictureLater("year", 8500);
    ask(79, 90, 9000);
    pictureLater("chosen", 10500);
    ask(52, 152, 11000);
    ask(70, 147, 12500);
    pictureLater("thisweek", 14000);
    ask(52, 152, 14500);
    ask(79, 96, 16000);
    pictureLater("w1", 17500);
    ask(52, 152, 18000);
    ask(79, 104, 19500);
    pictureLater("w2", 21000);
    ask(52, 152, 21500);
    ask(79, 106, 23000);
    pictureLater("w3", 24500);
    ask(5, 152, 25000);
    pictureLater("dayview", 26500);
    ask(118, 152, 27000);
    pictureLater("dgoto", 28500);
    ask(79, 90, 29000);
    pictureLater("d1", 30500);
    ask(118, 152, 31000);
    ask(79, 86, 32500);
    pictureLater("d2", 34000);
    ask(118, 152, 34500);
    ask(79, 84, 36000);
    pictureLater("d3", 37500);
    ask(118, 152, 38000);
    ask(70, 147, 39500);
    pictureLater("d4", 41000);
    ask(16, 152, 41500);
    ask(52, 152, 43000);
    ask(19, 100, 44500);
    ask(5, 152, 46000);
    pictureLater("s0", 47500);
    ask(16, 152, 48000);
    ask(52, 152, 49500);
    ask(139, 110, 51000);
    ask(5, 152, 52500);
    pictureLater("s1", 54000);
    ask(16, 152, 54500);
    ask(52, 152, 56000);
    ask(59, 100, 57500);
    ask(5, 152, 59000);
    pictureLater("s2", 60500);
    ask(16, 152, 61000);
    ask(52, 152, 62500);
    ask(19, 80, 64000);
    ask(5, 152, 65500);
    pictureLater("s3", 67000);
    ask(16, 152, 67500);
    ask(52, 152, 69000);
    ask(139, 80, 70500);
    ask(5, 152, 72000);
    pictureLater("s4", 73500);
    ask(16, 152, 74000);
    ask(14, 175, 75500);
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
