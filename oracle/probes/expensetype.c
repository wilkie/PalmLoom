/*
 * An expense's type and date changed in Expense's list: the host taps
 * New, pictured; types Lunch, which chooses the type by its letters,
 * pictured while the blinking insertion point is off; taps away from it,
 * pictured; taps the type, which selects the row, pictured; taps it again:
 * the types popped up from Lunch, arrows up and down, pictured; Mileage,
 * its amount in miles, pictured; the date: the System's Date, pictured;
 * the 15th, pictured; then Applications, which stops it
 * (oracle/host/record.lua). ExpenseDB after: its records' attributes and
 * IDs and their bytes, which Expense made here; its application info by
 * size and CRC. Screens by hash only.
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
    DmOpenRef db = DmOpenDatabaseByTypeCreator('DATA', 'exps', dmModeReadOnly);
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
        /* Expense's own, made here, so its bytes; but for the sixth, after
         * the currency and before the strings, which Expense leaves as its
         * stack was -- 0x70 on the reference, nothing a program is told --
         * so it is not recorded. */
        if (size > 5 && size <= 64) {
            UInt8 copy[64];
            MemMove(copy, bytes, (Int32)size);
            copy[5] = 0;
            probeHex(probeResult, copy, (UInt16)size);
            probe("bytes", args, probeResult);
        } else {
            p = probeNumber(probeResult, (Int32)size);
            *p++ = ' ';
            probeNumber(p, (Int32)crc32(bytes, (UInt16)size));
            probe("hashed", args, probeResult);
        }
        MemHandleUnlock(h);
    }
    DmCloseDatabase(db);
}

/* ExpenseDB's application info, where its categories are: its size and CRC,
 * for the names in it are the ROM's; and the fourth category's name, the
 * one the probe typed. */
static void categories(void)
{
    DmOpenRef db = DmOpenDatabaseByTypeCreator('DATA', 'exps', dmModeReadOnly);
    LocalID id, info = 0;
    UInt16 card;
    UInt8 *p;
    Char name[dmCategoryLength], *q;

    if (!db)
        return;
    DmOpenDatabaseInfo(db, &id, 0, 0, &card, 0);
    DmDatabaseInfo(card, id, 0, 0, 0, 0, 0, 0, 0, &info, 0, 0, 0);
    number("app info", "", info != 0);
    if (info) {
        p = MemLocalIDToLockedPtr(info, card);
        q = probeNumber(probeResult, (Int32)MemPtrSize(p));
        *q++ = ' ';
        probeNumber(q, (Int32)crc32(p, (UInt16)MemPtrSize(p)));
        probe("app info hashed", "", probeResult);
        MemPtrUnlock(p);
    }
    CategoryGetName(db, 3, name);
    probe("category", "3", name);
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

    records("before");
    app = DmFindDatabase(0, "Expense");
    if (!app) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    ask(15, 152, 2500);
    pictureLater("new", 3500);
    probe("key", "type Lunch after 4000", "0");
    pictureLater("typed", 4700);
    ask(80, 100, 5500);
    pictureLater("left", 6500);
    ask(75, 23, 7000);
    pictureLater("type", 8000);
    ask(75, 23, 8500);
    pictureLater("again", 9500);
    ask(80, 34, 10000);
    pictureLater("mileage", 11000);
    ask(8, 23, 11500);
    pictureLater("date", 12500);
    ask(99, 100, 13000);
    pictureLater("dated", 14000);
    ask(14, 175, 14500);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");

    records("after");
    categories();

    probeEnd();
    return 0;
}
