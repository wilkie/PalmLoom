/*
 * The scroll button in Memo Pad: fifteen memos added after the ROM's two,
 * "Memo 1" to "Memo 15", Unfiled, the first of thirty lines. Memo Pad
 * launched, its list pictured; the host presses the scroll button down,
 * pictured; down again, at the list's end, pictured; up, pictured. It
 * taps Memo 1, pictured; presses down, pictured; down again, past its
 * end, to the memos after it, pictured; up, back to it, pictured; then
 * Applications, which stops it (oracle/host/record.lua). Each press is
 * two keys, as the button goes down and as it is let go
 * (case:buttonpress). Screens by hash only.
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

static void button(const Char *which, Int32 after)
{
    Char args[40];

    StrCopy(args, "press ");
    StrCat(args, which);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("button", args, "50");
}

/* Fifteen memos, "Memo 1" to "Memo 15", added after the ROM's, Unfiled;
 * the first of thirty lines, "Memo 1" and "Line 2" to "Line 30". */
static void add(void)
{
    DmOpenRef db;
    LocalID id = DmFindDatabase(0, "MemoDB");
    UInt16 i;

    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 1; i <= 15; i++) {
        Char text[300];
        UInt16 at = dmMaxRecordIndex;
        MemHandle h;

        StrCopy(text, "Memo ");
        StrIToA(text + 5, i);
        if (i == 1) {
            UInt16 line;

            for (line = 2; line <= 30; line++) {
                StrCat(text, "\nLine ");
                StrIToA(text + StrLen(text), line);
            }
        }
        h = DmNewRecord(db, &at, StrLen(text) + 1);
        DmWrite(MemHandleLock(h), 0, text, StrLen(text) + 1);
        MemHandleUnlock(h);
        DmReleaseRecord(db, at, true);
    }
    number("records", "", DmNumRecords(db));
    DmCloseDatabase(db);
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

    add();
    memo = DmFindDatabase(0, "Memo Pad");
    if (!memo) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    pictureLater("launch", 2000);
    button("down", 2500);
    pictureLater("down", 3500);
    button("down", 4000);
    pictureLater("down2", 5000);
    button("up", 5500);
    pictureLater("up", 6500);
    ask(60, 45, 7000);
    pictureLater("memo", 8500);
    button("down", 9000);
    pictureLater("memodown", 10000);
    button("down", 10500);
    pictureLater("memodown2", 11500);
    button("up", 12000);
    pictureLater("memoup", 13000);
    ask(14, 175, 13500);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    probeEnd();
    return 0;
}
