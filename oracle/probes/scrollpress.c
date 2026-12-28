/*
 * The insertion point after a page's scrolling: a long memo in Memo Pad, its
 * page scrolled down by the button, pictured six times a tenth of a second
 * and more apart, and again by it, pictured so; and Applications. A field's
 * lines drawn again take the time the insertion point waits. Screens by
 * hash only.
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
    ask(60, 45, 2000);
    button("down", 3500);
    pictureLater("first 400", 3900);
    pictureLater("first 550", 4050);
    pictureLater("first 700", 4200);
    pictureLater("first 850", 4350);
    pictureLater("first 1000", 4500);
    pictureLater("first 1150", 4650);
    button("down", 5400);
    pictureLater("second 400", 5800);
    pictureLater("second 550", 5950);
    pictureLater("second 700", 6100);
    pictureLater("second 850", 6250);
    pictureLater("second 1000", 6400);
    pictureLater("second 1150", 6550);
    ask(14, 175, 7400);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    probeEnd();
    return 0;
}
