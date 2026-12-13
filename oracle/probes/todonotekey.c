/*
 * A key typed into a to-do's note scrolled away from it, the ROM's To
 * Do List: "Call" typed into its list, keys queued before it is
 * launched, which makes a to-do; Menu and Attach Note, the note view;
 * sixty words typed into it, five at a time a second and a half apart
 * (the key queue drops keys queued faster), the note fifteen lines,
 * pictured; the scroll button up, the note at its top, pictured; X typed;
 * the scroll button down, pictured; and Applications, which stops it.
 * The host queues keys as the program next calls EvtGetEvent or
 * InsPtCheckBlink (oracle/host/record.lua): with the insertion point out
 * of sight nothing blinks, and To Do, waiting for ever, takes the X only
 * as the scroll button wakes it. The X scrolls the note to it, at its
 * end, and the button finds nothing more to scroll: its trace,
 * `FldScrollable` alone. The pictures are taken when the insertion point
 * is off on both ROMs, and none between the X and the button. ToDoDB
 * after: its own first record, the ROM's, by size and hash; the typed
 * one's size, its last twelve bytes, and its first hundred, which are
 * the probe's. Screens by hash only.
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
        number("size", args, (Int32)size);
        p = probeResult;
        for (k = size > 12 ? size - 12 : 0; k < size; k++) {
            *p++ = "0123456789ABCDEF"[bytes[k] >> 4];
            *p++ = "0123456789ABCDEF"[bytes[k] & 15];
        }
        *p = 0;
        probe("tail", args, probeResult);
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
    ask(14, 206, 2500);
    ask(40, 30, 4000);
    probe("key", "type word01 word02 word03 word04 word05  after 5000", "0");
    probe("key", "type word06 word07 word08 word09 word10  after 6500", "0");
    probe("key", "type word11 word12 word13 word14 word15  after 8000", "0");
    probe("key", "type word16 word17 word18 word19 word20  after 9500", "0");
    probe("key", "type word21 word22 word23 word24 word25  after 11000", "0");
    probe("key", "type word26 word27 word28 word29 word30  after 12500", "0");
    probe("key", "type word31 word32 word33 word34 word35  after 14000", "0");
    probe("key", "type word36 word37 word38 word39 word40  after 15500", "0");
    probe("key", "type word41 word42 word43 word44 word45  after 17000", "0");
    probe("key", "type word46 word47 word48 word49 word50  after 18500", "0");
    probe("key", "type word51 word52 word53 word54 word55  after 20000", "0");
    probe("key", "type word56 word57 word58 word59 word60  after 21500", "0");
    pictureLater("written", 23000);
    probe("button", "press up after 24000", "200");
    pictureLater("up", 25500);
    probe("key", "type X after 26000", "0");
    probe("button", "press down after 28000", "200");
    pictureLater("paged down", 28900);
    ask(14, 175, 30000);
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
