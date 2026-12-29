/*
 * Memo Pad's Edit Categories, its list of fifteen categories as
 * `memocatpage` makes them, and the pen moved on it: put down on an item
 * and lifted on another, and beside the list; held above it and below
 * it, where it scrolls; put down on its arrow and lifted off it; and put
 * down above the list and lifted on it. The display pictured after each
 * and while the pen is held; then OK, and Applications, which stops Memo
 * Pad (oracle/host/record.lua), and MemoDB as `memocatfull` records it.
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

static void drag(const Char *points, Int32 after, Int32 length)
{
    Char args[60];

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probeNumber(probeResult, length);
    probe("pen", args, probeResult);
}

/* Memo Pad's first memo put in Business, the category after Unfiled. */
static void filed(void)
{
    DmOpenRef db = DmOpenDatabaseByTypeCreator('DATA', 'memo', dmModeReadWrite);
    UInt16 attr;

    if (!db)
        return;
    if (DmNumRecords(db) > 0 && DmRecordInfo(db, 0, &attr, 0, 0) == 0) {
        attr = (UInt16)((attr & ~dmRecAttrCategoryMask) | 1);
        number("filed", "", DmSetRecordInfo(db, 0, &attr, 0));
    }
    DmCloseDatabase(db);
}

static void named(void)
{
    DmOpenRef db = DmOpenDatabaseByTypeCreator('DATA', 'memo', dmModeReadWrite);
    LocalID id, info = 0;
    UInt16 card, i;
    MemPtr p;
    Char name[16];

    if (!db)
        return;
    DmOpenDatabaseInfo(db, &id, 0, 0, &card, 0);
    DmDatabaseInfo(card, id, 0, 0, 0, 0, 0, 0, 0, &info, 0, 0, 0);
    p = info ? MemLocalIDToLockedPtr(info, card) : 0;
    if (p) {
        for (i = 3; i < 16; i++) {
            MemSet(name, sizeof name, 0);
            StrCopy(name, "Cat ");
            if (i >= 10) {
                name[4] = '1';
                name[5] = (Char)('0' + i - 10);
            } else
                name[4] = (Char)('0' + i);
            DmWrite(p, 2 + i * 16, name, 16);
        }
        MemPtrUnlock(p);
    }
    number("named", "", p != 0);
    DmCloseDatabase(db);
}

static void memos(const Char *when)
{
    DmOpenRef db = DmOpenDatabaseByTypeCreator('DATA', 'memo', dmModeReadOnly);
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
        if (size < 64) {
            probeHex(probeResult, bytes, (UInt16)size);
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

/* MemoDB's application info, where its categories are: its size and CRC,
 * for the names in it are the ROM's; and the fourth category's name, the
 * one the probe typed. */
static void categories(void)
{
    DmOpenRef db = DmOpenDatabaseByTypeCreator('DATA', 'memo', dmModeReadOnly);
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

/* Memo Pad's preferences keep a record's unique ID at 14: its low twelve
 * bits only, as above. Bytes 9 and 13 are padding after a byte, which
 * Memo Pad leaves as its stack was -- what the system's own calls left
 * there, not anything a program is told -- so they are not recorded. */
static void shown(const Char *args, UInt8 *buffer, UInt16 size)
{
    if (size >= 18) {
        buffer[9] = 0;
        buffer[13] = 0;
        buffer[15] = 0;
        buffer[16] &= 0x0F;
    }
    probeHex(probeResult, buffer, size < 64 ? size : 64);
    probe("memo bytes", args, probeResult);
}

static void preferences(void)
{
    UInt8 buffer[64];
    UInt16 size = sizeof buffer;
    Int16 version;

    MemSet(buffer, sizeof buffer, 0xAA);
    version = PrefGetAppPreferences('memo', 0, buffer, &size, true);
    number("memo", "saved", version);
    number("memo size", "saved", size);
    if (version != noPreferenceFound)
        shown("saved", buffer, size);
    size = sizeof buffer;
    version = PrefGetAppPreferences('memo', 0, buffer, &size, false);
    number("memo", "unsaved", version);
    number("memo size", "unsaved", size);
    if (version != noPreferenceFound)
        shown("unsaved", buffer, size);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID memo;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    memos("before");
    memo = DmFindDatabase(0, "Memo Pad");
    if (!memo) {
        probeEnd();
        return 0;
    }

    filed();
    named();
    memos("filed");
    probeNote("launch");
    ask(145, 5, 2000);
    pictureLater("popup", 3000);
    probe("button", "press down after 3500", "200");
    pictureLater("paged", 4500);
    ask(140, 150, 5000);
    pictureLater("opened", 6000);
    drag("60,42 60,75 60,75", 6500, 500);
    pictureLater("dragged", 7500);
    drag("60,42 158,60 158,60", 8000, 500);
    pictureLater("beside", 9000);
    drag("60,42 60,10 60,10 60,10", 9500, 1500);
    pictureLater("held above", 10700);
    pictureLater("above", 11700);
    drag("60,100 60,140 60,140 60,140", 12200, 1500);
    pictureLater("held below", 13400);
    pictureLater("below", 14400);
    drag("148,31 60,80 60,80", 14900, 500);
    pictureLater("off the arrow", 15900);
    drag("100,20 60,75 60,75", 16400, 500);
    pictureLater("from above", 17400);
    ask(17, 147, 17900);
    pictureLater("closed", 18900);
    ask(14, 175, 19900);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");

    memos("after");
    categories();
    preferences();

    probeEnd();
    return 0;
}
