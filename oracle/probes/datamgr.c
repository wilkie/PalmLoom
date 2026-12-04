/*
 * The Data Manager, on a database the probe makes and deletes: records
 * made, written, found, moved, released, deleted and removed.
 *
 * No address, LocalID or date is recorded: what is recorded is counts,
 * error codes, attributes, sizes and the bytes of records. A record's ID is
 * recorded as how far it is from the database's first: where the IDs
 * begin differs between the retail and the debug ROM, and is the system's.
 *
 * * `create`: DmCreateDatabase, again, and DmFindDatabase of it and of a
 *   name there is not; DmGetLastErr after each.
 * * `open`: DmOpenDatabase, DmOpenDatabaseInfo, the header DmDatabaseInfo
 *   gives a database just made.
 * * `records`: DmNewRecord at the end, at the start and past the end; the
 *   attributes and IDs each is given; DmReleaseRecord, dirty and not.
 * * `write`: DmWrite, DmStrCopy, DmSet, DmWriteCheck, and the bytes a
 *   record holds after. DmWriteCheck past a record's end is not asked: it
 *   is a fatal error on the retail ROM, "DataMgr.c, Line:5206,
 *   DmWriteCheck failed" (seen on the screen, not recorded).
 * * `find`, `move`, `resize`, `info`, `category`.
 *   DmMoveRecord from an index past the end is not asked: it is a fatal
 *   error, "DataMgr.c, Line:6503, Index out of range" (seen on the
 *   screen). Nor is DmRemoveRecord past the end, which is not tried.
 * * `delete`: DmDeleteRecord, which leaves the record; DmRemoveRecord,
 *   which does not; DmQueryRecord of each.
 * * `close`: DmDeleteDatabase while open, after, and again.
 */

#include "probe.h"

#define OWN 0x504C7062UL /* PLpb */
#define DATA 0x44415441UL /* DATA */
static const Char name[] = "PalmLoom datamgr";

/* The database's first record's ID: the rest are recorded from it, since
 * where its IDs begin is the system's state, not the database's. */
static UInt32 first;
static LocalID self;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* A record's attributes and ID, after its index. */
static void info(DmOpenRef db, const Char *args, UInt16 index)
{
    UInt16 attributes = 0xFFFF;
    UInt32 id = 0xFFFFFFFFUL;
    LocalID chunk = 1;
    Err err = DmRecordInfo(db, index, &attributes, &id, &chunk);
    Char *p = probeNumber(probeResult, err);

    *p++ = ' ';
    p = probeNumber(p, attributes);
    *p++ = ' ';
    p = probeNumber(p, (Int32)(id - first));
    *p++ = ' ';
    probeNumber(p, chunk != 0);
    probe("info", args, probeResult);
}

/* Every record's first byte, in order: `-` for one with no chunk, `0` for
 * one of no bytes. */
static void contents(DmOpenRef db, const Char *args)
{
    UInt16 index, count = DmNumRecords(db);
    Char *p = probeResult;

    for (index = 0; index < count; index++) {
        MemHandle h = DmQueryRecord(db, index);

        if (index)
            *p++ = ' ';
        if (!h) {
            *p++ = '-';
        } else {
            const Char *bytes = (const Char *)MemHandleLock(h);
            UInt32 size = MemHandleSize(h);

            /* A letter, or `.` for a byte that is none. */
            *p++ = !size ? '0' : (bytes[0] >= 'A' && bytes[0] <= 'z') ? bytes[0] : '.';
            MemHandleUnlock(h);
        }
    }
    *p = 0;
    probe("contents", args, probeResult);
}

/* The database's modification number. */
static void modified(const Char *args)
{
    UInt32 number = 0xFFFFFFFFUL;

    DmDatabaseInfo(0, self, 0, 0, 0, 0, 0, 0, &number, 0, 0, 0, 0);
    probeNumber(probeResult, (Int32)number);
    probe("modification number", args, probeResult);
}

/* A new record of one letter, released clean: its index. */
static UInt16 add(DmOpenRef db, UInt16 at, Char letter)
{
    MemHandle h = DmNewRecord(db, &at, 4);

    if (h) {
        void *p = MemHandleLock(h);

        DmSet(p, 0, 4, (UInt8)letter);
        MemHandleUnlock(h);
        DmReleaseRecord(db, at, false);
    }
    return at;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id, again;
    DmOpenRef db;
    MemHandle h, g;
    UInt16 at, index, attributes, version, openCount, mode, card;
    UInt32 created, changed, backedUp, modNum, uid;
    LocalID appInfo, sortInfo;
    Boolean resDB;
    Char *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("create");
    number("create", "find, before", DmFindDatabase(0, name) != 0);
    number("create", "last error, after", DmGetLastErr());
    number("create", "create", DmCreateDatabase(0, name, OWN, DATA, false));
    number("create", "create again", DmCreateDatabase(0, name, OWN, DATA, false));
    id = self = DmFindDatabase(0, name);
    number("create", "find, after", id != 0);
    number("create", "a name 32 long", DmCreateDatabase(0, "0123456789012345678901234567890X", OWN, DATA, false));

    probeNote("open");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    number("open", "opened", db != 0);
    openCount = mode = card = 99;
    resDB = 9;
    again = 0;
    number("open", "info", DmOpenDatabaseInfo(db, &again, &openCount, &mode, &card, &resDB));
    number("open", "info, the same database", again == id);
    number("open", "info, open count", openCount);
    number("open", "info, mode", mode);
    number("open", "info, card", card);
    number("open", "info, resource database", resDB);
    attributes = version = 99;
    modNum = backedUp = 99;
    appInfo = sortInfo = 1;
    created = changed = 0;
    DmDatabaseInfo(0, id, 0, &attributes, &version, &created, &changed, &backedUp, &modNum, &appInfo,
                   &sortInfo, 0, 0);
    number("open", "header, attributes", attributes);
    number("open", "header, version", version);
    number("open", "header, made and changed together", created == changed);
    number("open", "header, backed up", (Int32)backedUp);
    number("open", "header, modification number", (Int32)modNum);
    number("open", "header, app info", appInfo != 0);
    number("open", "records", DmNumRecords(db));

    probeNote("records");
    at = dmMaxRecordIndex;
    h = DmNewRecord(db, &at, 10);
    DmRecordInfo(db, 0, 0, &first, 0);
    number("records", "the first ID, its low 12 bits", (Int32)(first & 0xFFF));
    number("records", "the first ID, the rest is not nought", (first >> 12) != 0);
    modified("one new");
    number("records", "new at the end, its index", at);
    number("records", "new at the end, its size", MemHandleSize(h));
    number("records", "new, in a storage heap", MemHandleDataStorage(h));
    number("records", "new, lock count", MemHandleLockCount(h));
    info(db, "new, before release", 0);
    number("records", "release, dirty", DmReleaseRecord(db, 0, true));
    info(db, "released dirty", 0);
    modified("one new, released dirty");
    at = 0;
    h = DmNewRecord(db, &at, 4);
    number("records", "new at the start, its index", at);
    modified("two new");
    number("records", "release, clean", DmReleaseRecord(db, 0, false));
    modified("two new, released clean");
    info(db, "released clean", 0);
    info(db, "the first, now second", 1);
    at = 77;
    h = DmNewRecord(db, &at, 4);
    number("records", "new past the end, its index", at);
    DmReleaseRecord(db, at, false);
    info(db, "past the end", at);
    number("records", "records", DmNumRecords(db));
    modified("three new, released");

    probeNote("write");
    h = DmGetRecord(db, 1);
    info(db, "got", 1);
    p = (Char *)MemHandleLock(h);
    number("write", "write", DmWrite(p, 0, "abcdefghij", 10));
    number("write", "str copy", DmStrCopy(p, 2, "XY"));
    number("write", "set", DmSet(p, 6, 2, '#'));
    number("write", "check, inside", DmWriteCheck(p, 8, 2));
    probeHex(probeResult, (const UInt8 *)p, 10);
    probe("write", "the bytes", probeResult);
    MemHandleUnlock(h);
    modified("written, before release");
    DmReleaseRecord(db, 1, false);
    info(db, "written and released clean", 1);
    modified("written, released clean");
    add(db, dmMaxRecordIndex, 'd');
    add(db, dmMaxRecordIndex, 'e');
    contents(db, "after writing");

    probeNote("find");
    DmRecordInfo(db, 1, 0, &uid, 0);
    index = 99;
    number("find", "by its ID", DmFindRecordByID(db, uid, &index));
    number("find", "by its ID, the index", index);
    index = 99;
    number("find", "an ID there is not", DmFindRecordByID(db, 0xABCDEF, &index));
    number("find", "an ID there is not, the index", index);

    probeNote("move");
    number("move", "0 to 3", DmMoveRecord(db, 0, 3));
    contents(db, "0 to 3");
    modified("moved");
    number("move", "4 to 0", DmMoveRecord(db, 4, 0));
    contents(db, "4 to 0");
    number("move", "1 to 5", DmMoveRecord(db, 1, 5));
    contents(db, "1 to 5");
    number("move", "2 to 2", DmMoveRecord(db, 2, 2));

    probeNote("resize");
    g = DmResizeRecord(db, 0, 300);
    number("resize", "to 300", g != 0);
    number("resize", "to 300, its size", MemHandleSize(DmQueryRecord(db, 0)));
    number("resize", "to 300, the same handle", g == DmQueryRecord(db, 0));
    g = DmResizeRecord(db, 0, 2);
    number("resize", "to 2, its size", MemHandleSize(DmQueryRecord(db, 0)));
    info(db, "resized", 0);
    modified("resized");

    probeNote("category");
    attributes = 3 | dmRecAttrSecret;
    number("category", "set info", DmSetRecordInfo(db, 2, &attributes, 0));
    info(db, "category 3, secret", 2);
    uid = 0x123456;
    number("category", "set its ID", DmSetRecordInfo(db, 2, 0, &uid));
    uid = 0;
    DmRecordInfo(db, 2, 0, &uid, 0);
    number("category", "its ID, read back", (Int32)uid);
    modified("info set");
    number("category", "in category 0", DmNumRecordsInCategory(db, 0));
    number("category", "in category 3", DmNumRecordsInCategory(db, 3));
    number("category", "in all", DmNumRecordsInCategory(db, dmAllCategories));
    attributes = dmRecAttrBusy | dmRecAttrDelete;
    number("category", "set busy and delete", DmSetRecordInfo(db, 3, &attributes, 0));
    info(db, "busy and delete asked", 3);

    probeNote("delete");
    number("delete", "delete 0", DmDeleteRecord(db, 0));
    info(db, "deleted", 0);
    number("delete", "deleted, query is nil", DmQueryRecord(db, 0) == 0);
    number("delete", "records", DmNumRecords(db));
    number("delete", "in all categories", DmNumRecordsInCategory(db, dmAllCategories));
    modified("deleted");
    number("delete", "remove 1", DmRemoveRecord(db, 1));
    modified("removed");
    number("delete", "removed, records", DmNumRecords(db));
    contents(db, "removed");

    probeNote("close");
    number("close", "delete the database while open", DmDeleteDatabase(0, id));
    number("close", "close", DmCloseDatabase(db));
    number("close", "delete the database", DmDeleteDatabase(0, id));
    number("close", "find it after", DmFindDatabase(0, name) != 0);
    number("close", "last error", DmGetLastErr());

    probeEnd();
    return 0;
}
