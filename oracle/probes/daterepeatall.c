/*
 * A weekly repeat in the Date Book's Change Repeat dialog, the ROM's:
 * "Lunch" typed into its day view, keys queued before it is launched,
 * which makes an appointment of no time; the host taps Details..., then
 * the Repeat trigger: Change Repeat, None chosen; Week, every week on
 * Thursday; Monday, on Mon and Thu, pictured when the Every field's
 * blinking insertion point is off; the End on popup, its two items;
 * Choose Date...: Ending On, a year's days; the 31st, which ends it on
 * Sat 1/31/98; OK, Event Details' Repeat Weekly; OK, the day view, the
 * appointment marked as repeating; Menu and Delete Event..., which asks
 * whether to apply it to this occurrence or all, pictured; All, pictured:
 * Delete Event, Save archive copy on PC checked; OK, the day left empty,
 * pictured; then Applications, which stops it (oracle/host/record.lua).
 * DatebookDB after, the record archived. Screens by hash only.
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
    ask(75, 27, 4750);
    pictureLater("week", 5750);
    ask(81, 80, 6250);
    pictureLater("monday", 6810);
    ask(90, 63, 7800);
    pictureLater("endon", 8750);
    ask(100, 76, 9250);
    pictureLater("choose", 10250);
    ask(148, 121, 10750);
    pictureLater("ending", 11750);
    ask(20, 147, 12250);
    pictureLater("ok", 13250);
    ask(20, 147, 13750);
    pictureLater("saved", 14750);
    ask(14, 206, 15250);
    ask(45, 31, 16750);
    pictureLater("delete", 17750);
    ask(60, 147, 18250);
    pictureLater("after all", 19250);
    ask(20, 146, 19750);
    pictureLater("deleted", 20750);
    ask(14, 175, 21250);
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
