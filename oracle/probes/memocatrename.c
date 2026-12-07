/*
 * Memo Pad's Edit Categories, the System's dialog: the host taps the
 * list view's category trigger and Edit Categories..., pictured; taps
 * Business, pictured; Rename, pictured, types Work and taps nothing, for
 * the keys wait while text is selected, pictured; OK, pictured; taps
 * Personal, pictured; Delete, pictured; OK, pictured; the trigger again,
 * pictured, and a tap outside the list, pictured; then Applications, which stops it (oracle/host/record.lua). Then MemoDB as Memo Pad left it: its
 * records' attributes, IDs and sizes, their bytes by CRC only, for they
 * are the ROM's; and Memo Pad's preferences. Screens by hash only.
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

    probeNote("launch");
    ask(145, 5, 2000);
    ask(110, 50, 3500);
    pictureLater("edit", 5000);
    ask(60, 31, 5500);
    pictureLater("selected", 6500);
    ask(88, 147, 7000);
    pictureLater("renaming", 8500);
    probe("key", "type Work after 9000", "0");
    ask(80, 110, 9500);
    pictureLater("typed", 10500);
    ask(20, 147, 11000);
    pictureLater("renamed", 12000);
    ask(60, 31, 12500);
    pictureLater("chosen", 13500);
    ask(134, 147, 14000);
    pictureLater("deleted", 15000);
    ask(17, 147, 15500);
    pictureLater("closed", 16500);
    ask(145, 5, 17000);
    pictureLater("listed", 18000);
    ask(80, 130, 18500);
    pictureLater("left", 19500);
    ask(14, 175, 20000);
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
