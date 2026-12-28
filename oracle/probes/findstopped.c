/*
 * Find stopped by the pen, over To Do's list: "zqzq", found nowhere,
 * typed, and OK tapped; a blank place in the results tapped while they are
 * looked for, pictured; Find More, pictured; Cancel, pictured; Find again,
 * and its Stop tapped as it looks, pictured; Cancel if it is there, and
 * Applications. Screens by hash only.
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

static void database(const Char *name)
{
    LocalID id = DmFindDatabase(0, name);
    UInt32 type = 0, creator = 0;
    UInt16 attributes = 0;

    number("found", name, id != 0);
    if (!id)
        return;
    DmDatabaseInfo(0, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, &type, &creator);
    number("type", name, (Int32)type);
    number("creator", name, (Int32)creator);
    number("attributes", name, attributes);
}

static void records(const Char *name)
{
    LocalID id = DmFindDatabase(0, name);
    DmOpenRef db;
    UInt16 i, n, attr;
    UInt32 size, k;
    MemHandle h;
    UInt8 *bytes;
    Char args[16], *p;

    if (!id)
        return;
    db = DmOpenDatabase(0, id, dmModeReadOnly);
    if (!db)
        return;
    n = DmNumRecords(db);
    number("records", name, n);
    for (i = 0; i < n; i++) {
        StrCopy(args, "record ");
        probeNumber(args + 7, i);
        DmRecordInfo(db, i, &attr, 0, 0);
        number("attr", args, attr);
        h = DmQueryRecord(db, i);
        if (!h)
            continue;
        size = MemHandleSize(h);
        bytes = MemHandleLock(h);
        /* The first is To Do's own, the ROM's: by its size and hash. */
        if (i == 0) {
            number("size", args, (Int32)size);
            number("hash", args, (Int32)crc32(bytes, (UInt16)size));
            MemHandleUnlock(h);
            continue;
        }
        p = probeResult;
        for (k = 0; k < size && k < 100; k++) {
            *p++ = "0123456789ABCDEF"[bytes[k] >> 4];
            *p++ = "0123456789ABCDEF"[bytes[k] & 15];
        }
        *p = 0;
        MemHandleUnlock(h);
        probe("bytes", args, probeResult);
    }
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID todo;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("find");
    database("To Do List");
    todo = DmFindDatabase(0, "To Do List");
    if (!todo) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    {
        const Char *c;
        for (c = "Call"; *c; c++)
            EvtEnqueueKey(*c, 0, 0);
    }
    ask(146, 206, 2000);
    probe("key", "type zqzq after 3500", "0");
    ask(25, 146, 5000);
    ask(130, 120, 5570);
    pictureLater("stopped", 6800);
    ask(73, 147, 7400);
    pictureLater("more", 9000);
    ask(25, 147, 9600);
    pictureLater("cancelled", 10600);
    ask(146, 206, 11200);
    ask(25, 146, 12500);
    ask(25, 147, 13080);
    pictureLater("stop", 14300);
    ask(25, 147, 14900);
    pictureLater("left", 15900);
    ask(14, 175, 16500);
    err = SysAppLaunch(0, todo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    database("ToDoDB");
    records("ToDoDB");

    probeEnd();
    return 0;
}
