/*
 * Undo in Memo Pad of a Paste over a selection and of typing over one:
 * the host types Ab, which begins a new memo; from the silkscreen's Menu,
 * Edit's Select All and Copy; taps after the text and types c; Select
 * All and Paste, pictured, which puts Ab over Abc; Undo, pictured; the
 * menu opened again, pictured; Select All, pictured, and types Y, then
 * taps nothing, pictured; the menu again, pictured, and Undo, pictured;
 * Done, the list pictured; and Applications, which stops it. Then MemoDB
 * as Memo Pad left it: its records' attributes, IDs and sizes, their
 * bytes by CRC only where they are the ROM's; and Memo Pad's preferences.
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
    probe("key", "type Ab after 2000", "0");
    ask(14, 206, 3000);
    ask(60, 7, 4000);
    ask(60, 62, 5000);
    ask(14, 206, 6000);
    ask(60, 42, 7000);
    ask(100, 24, 8000);
    probe("key", "type c after 8700", "0");
    pictureLater("written", 9500);
    ask(14, 206, 10000);
    ask(60, 62, 11000);
    ask(14, 206, 12000);
    ask(60, 53, 13000);
    pictureLater("pasted", 14000);
    ask(14, 206, 14500);
    ask(60, 20, 15500);
    pictureLater("unpasted", 16500);
    ask(14, 206, 17500);
    pictureLater("menu", 18500);
    ask(60, 62, 19000);
    pictureLater("selected", 20000);
    probe("key", "type Y after 21000", "0");
    /* With a selection there is no insertion point to blink, and the key
     * waits for the next event: a tap on nothing. */
    ask(110, 152, 21300);
    pictureLater("typed", 22300);
    ask(14, 206, 22500);
    pictureLater("again", 23200);
    ask(60, 20, 23500);
    pictureLater("untyped", 24500);
    ask(12, 154, 25500);
    pictureLater("listed", 26500);
    ask(14, 175, 27500);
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
