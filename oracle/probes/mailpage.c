/*
 * The scroll button in Mail: Mail launched and stopped, so that it makes
 * MailDB; twenty messages added after the ROM's, 1998-12-01 to 1998-12-20
 * at 9:00, flags 0 (which Mail shows as high priority, unread), subjects
 * "Note 01" to "Note 20", from "A", nothing else. Mail launched again,
 * its Inbox pictured; the host presses the scroll button down, pictured;
 * down again, at the list's end, pictured; up, pictured; then
 * Applications, which stops it (oracle/host/record.lua). Each press is
 * two keys (case:buttonpress). Screens by hash only.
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

/* Twenty items, "Task 01" to "Task 20", priority 5, no due date, no
 * note, after the ROM's, Unfiled. */
static void add(void)
{
    DmOpenRef db;
    LocalID id = DmFindDatabase(0, "MailDB");
    UInt16 i;

    number("found", "", id != 0);
    if (!id)
        return;
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 1; i <= 20; i++) {
        /* 1998-12-01 + i, 9:00, flags 0 (unread), then subject "Note i",
         * from "A", to, cc, bcc, reply to, sent to, body all empty. */
        UInt8 record[24] = {0};
        UInt16 at = dmMaxRecordIndex, d = ((1998 - 1904) << 9) | (12 << 5) | i;
        MemHandle h;

        record[0] = d >> 8;
        record[1] = d & 0xFF;
        record[2] = 9;
        StrCopy((Char *)record + 6, "Note ");
        record[11] = '0' + i / 10;
        record[12] = '0' + i % 10;
        record[14] = 'A';
        h = DmNewRecord(db, &at, 22);
        DmWrite(MemHandleLock(h), 0, record, 22);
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

    memo = DmFindDatabase(0, "Mail");
    if (!memo) {
        probeEnd();
        return 0;
    }
    ask(14, 175, 1500);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    add();

    probeNote("launch");
    pictureLater("launch", 2000);
    button("down", 2500);
    pictureLater("down", 3500);
    button("down", 4000);
    pictureLater("down2", 5000);
    button("up", 5500);
    pictureLater("up", 6500);
    ask(14, 175, 7000);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    probeEnd();
    return 0;
}
