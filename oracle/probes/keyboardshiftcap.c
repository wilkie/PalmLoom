/*
 * The keyboard's shift and cap keys together: as keyboardtype, the
 * keyboard over a new memo, N in it; the host taps shift twice, then q;
 * cap, then shift, then w; shift again, then e; cap, then r; shift, then
 * cap, then t; cap, then y; cap and shift, then shift again, then u;
 * shift, then cap again, then i; then Done. Pictured after each pair, while
 * the blinking insertion point is off and well after the pen's lifting.
 * MemoDB before and after, and Memo Pad's preferences.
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

static void stroke(const Char *points, Int32 after)
{
    Char args[80];

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("pen", args, "1000");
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
    stroke("40,208 40,170 70,208 70,170", 1500);
    pictureLater("written", 3300);
    ask(33, 214, 3500);
    pictureLater("keyboard", 4700);
    ask(16, 128, 5000);
    ask(16, 128, 6200);
    pictureLater("twice", 6900);
    ask(8, 86, 7400);
    ask(12, 114, 8600);
    ask(16, 128, 9800);
    pictureLater("capshift", 10500);
    ask(20, 86, 11000);
    pictureLater("w", 12000);
    ask(16, 128, 12200);
    pictureLater("shiftagain", 13200);
    ask(33, 86, 13400);
    pictureLater("e", 14400);
    ask(12, 114, 14600);
    ask(46, 86, 15800);
    pictureLater("r", 16800);
    ask(16, 128, 17000);
    ask(12, 114, 18200);
    pictureLater("shiftcap", 18800);
    ask(59, 86, 19400);
    pictureLater("t", 20400);
    ask(12, 114, 20600);
    ask(72, 86, 21800);
    pictureLater("y", 22800);
    ask(12, 114, 23000);
    ask(16, 128, 24200);
    pictureLater("both", 24900);
    ask(16, 128, 25400);
    pictureLater("bothshift", 26100);
    ask(85, 86, 26600);
    pictureLater("u", 27600);
    ask(16, 128, 28800);
    pictureLater("both2", 29700);
    ask(12, 114, 30200);
    pictureLater("bothcap", 30900);
    ask(98, 86, 31400);
    pictureLater("i", 32400);
    ask(17, 147, 32600);
    pictureLater("done", 33700);
    ask(14, 175, 34400);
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
