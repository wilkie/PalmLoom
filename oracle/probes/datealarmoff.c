/*
 * The Date Book's alarm going off: the clock set to 9:54:52 on the first
 * of 1998, the Date Book launched on its day view; the host taps the
 * 10:00 row and types "Meet", an appointment of 10:00 to 11:00; taps
 * Details..., the Alarm check box, 5 minutes, and OK, which sets the
 * alarm for 9:55. The Date Book waits; the alarm goes off, the Date Book
 * launched for it, and its Reminder shows: the alarm clock, the text,
 * the times and the date, pictured; the host taps OK, the day view again,
 * pictured; then Applications, which stops it (oracle/host/record.lua).
 * After, the Date Book's alarm: none. DatebookDB after. Screens by hash
 * only.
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
    /* 1998-01-01 at 9:54:52: the alarm, 9:55, comes while it waits. */
    TimSetSeconds(0xB0D08D00UL + 35692UL);
    ask(40, 45, 2000);
    probe("key", "type Meet after 3000", "0");
    ask(81, 152, 4500);
    ask(61, 94, 5250);
    ask(20, 146, 6000);
    pictureLater("reminder", 10500);
    ask(25, 148, 11000);
    pictureLater("ok", 12000);
    ask(14, 175, 12500);
    err = SysAppLaunch(0, datebook, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    {
        UInt32 ref = 0, at;
        at = AlmGetAlarm(0, datebook, &ref);
        number("alarm", "", at ? (Int32)(at - (0xB0D08D00UL + 35692UL)) : -1);
        number("alarm ref", "", (Int32)ref);
    }
    database("DatebookDB");
    records("DatebookDB");

    probeEnd();
    return 0;
}
