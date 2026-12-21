/*
 * The hard buttons' up and down, the page keys, in Find: Memo Pad
 * launched, the host taps the silkscreen's Find and types "ab",
 * pictured; presses up, pictured; down, pictured; taps Cancel, pictured;
 * Cancel again, if the dialog is still there, and Applications, which
 * stops Memo Pad. MemoDB after. Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void database(const Char *name)
{
    LocalID id = DmFindDatabase(0, name);
    UInt16 records = 0;

    if (id) {
        DmOpenRef db = DmOpenDatabase(0, id, dmModeReadOnly);
        if (db) {
            records = DmNumRecords(db);
            DmCloseDatabase(db);
        }
    }
    number("records", name, id ? records : -1);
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

    database("MemoDB");
    memo = DmFindDatabase(0, "Memo Pad");
    if (!memo) {
        probeEnd();
        return 0;
    }

    ask(146, 206, 2000);
    probe("key", "type ab after 2500", "0");
    pictureLater("typed", 3450);
    probe("button", "press up after 3500", "200");
    pictureLater("up", 4750);
    probe("button", "press down after 5500", "200");
    pictureLater("down", 6750);
    ask(68, 146, 7000);
    pictureLater("cancel", 8000);
    ask(68, 146, 8500);
    pictureLater("cancel2", 9500);
    ask(14, 175, 10000);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    picture("after");
    database("MemoDB");

    probeEnd();
    return 0;
}
