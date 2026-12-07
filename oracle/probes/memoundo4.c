/*
 * Pasting over a selection too long for Undo in Memo Pad: the host taps
 * the first memo; from the silkscreen's Menu, Edit's Select All, Copy and
 * Paste, which asks first with an alert, pictured; Cancel, pictured;
 * Paste again, the menu opening on Record after the alert, pictured, and
 * OK, pictured; Undo, the menu pictured, and what it did; Done, the list
 * pictured; and Applications, which stops it. Then MemoDB as Memo Pad left it: its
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
    ask(40, 24, 2000);
    ask(14, 206, 3000);
    ask(60, 7, 4000);
    ask(60, 62, 5000);
    ask(14, 206, 6000);
    ask(60, 42, 7000);
    ask(14, 206, 8000);
    ask(60, 53, 9000);
    pictureLater("alert", 10500);
    ask(66, 147, 11000);
    pictureLater("cancelled", 12500);
    ask(14, 206, 13000);
    ask(60, 7, 13800);
    ask(60, 53, 14600);
    pictureLater("again", 16000);
    ask(20, 147, 16500);
    pictureLater("pasted", 17700);
    ask(14, 206, 18500);
    ask(60, 7, 19300);
    pictureLater("menu", 20000);
    ask(60, 20, 20500);
    pictureLater("undone", 21500);
    ask(12, 154, 23000);
    pictureLater("listed", 24000);
    ask(14, 175, 25000);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");

    memos("after");
    preferences();

    probeEnd();
    return 0;
}
