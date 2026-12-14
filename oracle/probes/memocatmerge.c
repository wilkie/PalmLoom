/*
 * Memo Pad's Edit Categories, the System's dialog, renaming: its first
 * memo put in Business, MemoDB then; the host taps the list view's
 * category trigger and Edit Categories..., pictured; a tap past the
 * list's items, pictured; one on nothing, pictured; Business, and a tap
 * past the items, pictured; Rename, pictured, and OK, the name as it was,
 * pictured; Rename, a tap into its field, eight backspaces and Personal
 * typed, pictured, and OK, which asks whether to merge them, pictured,
 * and Yes, pictured; Rename of Personal, a tap into its field and eight
 * backspaces, pictured, and OK on no name, pictured; OK, pictured; then
 * Applications, which stops it (oracle/host/record.lua). Then MemoDB as
 * Memo Pad left it: its records' attributes, IDs and sizes, their bytes
 * by CRC only, for they are the ROM's; and Memo Pad's preferences.
 * Screens by hash only. Typed keys come when the field's insertion point
 * blinks, so the field is tapped first.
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
    memos("filed");
    probeNote("launch");
    ask(145, 5, 2000);
    ask(110, 50, 3500);
    pictureLater("opened", 4500);
    ask(60, 118, 5000);
    pictureLater("past", 6000);
    ask(150, 120, 6500);
    pictureLater("nothing", 7500);
    ask(60, 31, 8000);
    ask(60, 118, 9000);
    pictureLater("past selected", 10000);
    ask(88, 147, 10500);
    pictureLater("renaming", 11500);
    ask(20, 147, 12000);
    pictureLater("same", 13000);
    ask(88, 147, 13500);
    ask(100, 124, 14500);
    probe("key", "type \b\b\b\b\b\b\b\bPersonal after 15500", "0");
    pictureLater("typed", 16600);
    ask(20, 147, 17500);
    pictureLater("merging", 18500);
    ask(20, 147, 19000);
    pictureLater("merged", 20000);
    ask(88, 147, 20500);
    ask(100, 124, 21500);
    probe("key", "type \b\b\b\b\b\b\b\b after 22500", "0");
    pictureLater("cleared", 23600);
    ask(20, 147, 24500);
    pictureLater("empty", 25500);
    ask(20, 147, 26000);
    pictureLater("closed", 27000);
    ask(14, 175, 28000);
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
