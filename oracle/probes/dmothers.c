/*
 * The data manager's calls programs make less often, of a database of
 * records and one of resources the probe makes and deletes.
 *
 * * `category`: DmMoveCategory, dirty and not, of records of two
 *   categories, one of them deleted, one secret.
 * * `secret`: DmRemoveSecretRecords, of a secret one and one deleted.
 * * `search`: DmSearchRecord of a record's handle, and of one of none.
 * * `open`: the databases open, by DmNextOpenDatabase and
 *   DmNextOpenResDatabase, to the last: how many times each is
 *   open, its mode and its name.
 * * `resources`: DmSetResourceInfo, its type, its ID and past the end;
 *   DmResizeResource; DmDetachResource and DmAttachResource.
 *
 * After each, what the database holds, and how far its modification
 * number has gone.
 */

#include "probe.h"

static LocalID ids[2];
static DmOpenRef dbs[2];
static UInt32 before[2];

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void changes(const Char *name, Int16 which)
{
    UInt32 now;

    DmDatabaseInfo(0, ids[which], 0, 0, 0, 0, 0, 0, &now, 0, 0, 0, 0);
    number("changes", name, (Int32)(now - before[which]));
    before[which] = now;
}

static void records(const Char *name)
{
    UInt16 i, attr;
    UInt32 unique;
    LocalID chunk;
    Char args[40];
    Char *p;

    number("records", name, DmNumRecords(dbs[0]));
    for (i = 0; i < DmNumRecords(dbs[0]); i++) {
        StrCopy(args, name);
        p = args + StrLen(args);
        *p++ = ' ';
        probeNumber(p, i);
        DmRecordInfo(dbs[0], i, &attr, &unique, &chunk);
        p = probeNumber(probeResult, attr);
        *p++ = ' ';
        p = probeNumber(p, (Int32)(unique & 0xFFF));
        *p++ = ' ';
        probeNumber(p, chunk != 0);
        probe("record", args, probeResult);
    }
    changes(name, 0);
}

static void resources(const Char *name)
{
    UInt16 i;
    DmResType type;
    DmResID id;
    Char args[40];
    Char *p;

    number("resources", name, DmNumResources(dbs[1]));
    for (i = 0; i < DmNumResources(dbs[1]); i++) {
        MemHandle h = DmGetResourceIndex(dbs[1], i);
        UInt8 *bytes;

        StrCopy(args, name);
        p = args + StrLen(args);
        *p++ = ' ';
        probeNumber(p, i);
        DmResourceInfo(dbs[1], i, &type, &id, 0);
        p = probeResult;
        MemMove(p, &type, 4);
        p += 4;
        *p++ = ' ';
        p = probeNumber(p, id);
        *p++ = ' ';
        p = probeNumber(p, (Int32)MemHandleSize(h));
        *p++ = ' ';
        bytes = MemHandleLock(h);
        probeNumber(p, bytes[0]);
        MemHandleUnlock(h);
        DmReleaseResource(h);
        probe("resource", args, probeResult);
    }
    changes(name, 1);
}

/* An open reference as the database it is of. */
static void open(const Char *function, Int16 n, DmOpenRef db)
{
    Char args[16];
    LocalID id;
    UInt16 card, mode, count;
    Char name[dmDBNameLength];
    Char *p;

    probeNumber(args, n);
    if (!db) {
        probe(function, args, "none");
        return;
    }
    DmOpenDatabaseInfo(db, &id, &count, &mode, &card, 0);
    DmDatabaseInfo(card, id, name, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    p = probeNumber(probeResult, count);
    *p++ = ' ';
    p = probeNumber(p, mode);
    *p++ = ' ';
    StrCopy(p, name);
    probe(function, args, probeResult);
}

static Int32 which(DmOpenRef db)
{
    return !db ? 0 : db == dbs[0] ? 1 : db == dbs[1] ? 2 : 3;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt8 attrs[7] = {1, 2, 1 | dmRecAttrSecret, 1, 2 | dmRecAttrSecret, 0, 1};
    DmOpenRef db;
    UInt16 i, at, attr;
    MemHandle h, other;
    UInt8 byte;
    DmResType type;
    DmResID id;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    DmCreateDatabase(0, "PLothers", 'PLpb', 'DATA', false);
    DmCreateDatabase(0, "PLotherres", 'PLpb', 'RSRC', true);
    ids[0] = DmFindDatabase(0, "PLothers");
    ids[1] = DmFindDatabase(0, "PLotherres");
    dbs[0] = DmOpenDatabase(0, ids[0], dmModeReadWrite | dmModeShowSecret);
    dbs[1] = DmOpenDatabase(0, ids[1], dmModeReadWrite);
    for (i = 0; i < 7; i++) {
        at = i;
        DmNewRecord(dbs[0], &at, 4);
        attr = attrs[i];
        DmSetRecordInfo(dbs[0], at, &attr, 0);
    }
    DmDeleteRecord(dbs[0], 3);
    records("made");

    probeNote("category");
    number("moved", "1 to 5", DmMoveCategory(dbs[0], 5, 1, false));
    records("clean");
    number("moved", "2 to 5, dirty", DmMoveCategory(dbs[0], 5, 2, true));
    records("dirty");
    number("moved", "9 to 1", DmMoveCategory(dbs[0], 1, 9, true));
    records("none");
    number("moved", "5 to 5", DmMoveCategory(dbs[0], 5, 5, true));
    records("itself");

    probeNote("search");
    h = DmQueryRecord(dbs[0], 5);
    db = 0;
    number("index", "record 5", (Int16)DmSearchRecord(h, &db));
    number("database", "record 5", which(db));
    other = MemHandleNew(4);
    db = dbs[0];
    number("index", "none", (Int16)DmSearchRecord(other, &db));
    number("database", "none", which(db));

    probeNote("secret");
    DmArchiveRecord(dbs[0], 4);
    records("archived");
    number("removed", "", DmRemoveSecretRecords(dbs[0]));
    records("removed");

    probeNote("open");
    db = 0;
    for (i = 0; i < 12; i++) {
        db = DmNextOpenDatabase(db);
        open("open", i, db);
        if (!db)
            break;
    }
    db = 0;
    for (i = 0; i < 12; i++) {
        db = DmNextOpenResDatabase(db);
        open("open of resources", i, db);
        if (!db)
            break;
    }

    probeNote("resources");
    for (i = 0; i < 3; i++) {
        h = DmNewResource(dbs[1], 'abcd', 1000 + i, 8 + i);
        byte = 'x' + i;
        DmWrite(MemHandleLock(h), 0, &byte, 1);
        MemHandleUnlock(h);
        DmReleaseResource(h);
    }
    resources("made");
    type = 'wxyz';
    id = 2000;
    number("set", "type", DmSetResourceInfo(dbs[1], 0, &type, 0));
    number("set", "ID", DmSetResourceInfo(dbs[1], 1, 0, &id));
    number("set", "past", DmSetResourceInfo(dbs[1], 3, &type, &id));
    number("last error", "past", DmGetLastErr());
    resources("set");
    h = DmGetResourceIndex(dbs[1], 1);
    number("same", "grown", DmResizeResource(h, 600) == h);
    DmReleaseResource(h);
    resources("grown");
    h = DmGetResourceIndex(dbs[1], 1);
    number("same", "shrunk", DmResizeResource(h, 2) == h);
    DmReleaseResource(h);
    resources("shrunk");
    h = DmGetResourceIndex(dbs[1], 0);
    DmReleaseResource(h);
    other = 0;
    number("detached", "0", DmDetachResource(dbs[1], 0, &other));
    number("same", "detached", other == h);
    resources("detached");
    number("attached", "", DmAttachResource(dbs[1], other, 'back', 3000));
    resources("attached");

    DmCloseDatabase(dbs[0]);
    DmCloseDatabase(dbs[1]);
    DmDeleteDatabase(0, ids[0]);
    DmDeleteDatabase(0, ids[1]);
    probeEnd();
    return 0;
}
