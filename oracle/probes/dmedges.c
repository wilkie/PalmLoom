/*
 * Calls asked of what is not there, where the device answers and does not
 * stop: the resource past the last, one found by its handle; a record
 * deleted, got and queried, and the last error after each; the size of a
 * database with one deleted and one removed; its modification number set;
 * a category of no such name; nothing sought by FindStrInStr; and the days
 * of months there are none of.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void sizes(const Char *name, LocalID id)
{
    UInt32 records = 0, total = 0, data = 0;

    number("DmDatabaseSize", name, DmDatabaseSize(0, id, &records, &total, &data));
    number("records", name, records);
    number("total", name, total);
    number("data", name, data);
}

static void attributes(const Char *name, DmOpenRef db, UInt16 index)
{
    UInt16 attr = 0;

    DmRecordInfo(db, index, &attr, 0, 0);
    number("attributes", name, attr);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef db;
    LocalID id;
    MemHandle h;
    UInt16 index, position = 99;
    UInt32 modification, modified;
    Int16 month;
    Char args[24];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    number("DmCreateDatabase", "resources", DmCreateDatabase(0, "Edge Resources", 'pLm1', 'Kind', true));
    id = DmFindDatabase(0, "Edge Resources");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    number("DmGetResourceIndex", "none", DmGetResourceIndex(db, 0) != 0);
    number("DmGetLastErr", "none", DmGetLastErr());
    h = DmNewResource(db, 'aaaa', 1, 10);
    DmReleaseResource(h);
    h = DmNewResource(db, 'bbbb', 2, 20);
    DmReleaseResource(h);
    number("DmGetResourceIndex", "past", DmGetResourceIndex(db, 2) != 0);
    number("DmGetLastErr", "index past", DmGetLastErr());
    h = DmGetResourceIndex(db, 1);
    number("DmGetLastErr", "index found", DmGetLastErr());
    number("DmFindResource", "by handle", DmFindResource(db, 0, 0, h));
    number("DmFindResource", "by handle, another's type", DmFindResource(db, 'aaaa', 1, h));
    DmReleaseResource(h);
    h = MemHandleNew(4);
    number("DmFindResource", "by no resource's handle", DmFindResource(db, 'aaaa', 1, h));
    MemHandleFree(h);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);

    number("DmCreateDatabase", "records", DmCreateDatabase(0, "Edge Records", 'pLm1', 'Kind', false));
    id = DmFindDatabase(0, "Edge Records");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (index = 0; index < 4; index++) {
        UInt16 at = dmMaxRecordIndex;

        DmNewRecord(db, &at, 10 + index);
        DmReleaseRecord(db, at, false);
    }
    sizes("four", id);
    number("DmDeleteRecord", "1", DmDeleteRecord(db, 1));
    attributes("deleted", db, 1);
    sizes("one deleted", id);
    number("DmQueryRecord", "deleted", DmQueryRecord(db, 1) != 0);
    number("DmGetLastErr", "query deleted", DmGetLastErr());
    number("DmGetRecord", "deleted", DmGetRecord(db, 1) != 0);
    number("DmGetLastErr", "get deleted", DmGetLastErr());
    attributes("deleted, got", db, 1);
    DmQueryRecord(db, 1);
    number("DmGetLastErr", "query deleted again", DmGetLastErr());
    number("DmGetRecord", "2", DmGetRecord(db, 2) != 0);
    number("DmGetLastErr", "got", DmGetLastErr());
    attributes("got", db, 2);
    DmReleaseRecord(db, 2, false);
    number("DmArchiveRecord", "3", DmArchiveRecord(db, 3));
    attributes("archived", db, 3);
    number("DmGetRecord", "archived", DmGetRecord(db, 3) != 0);
    attributes("archived, got", db, 3);
    number("DmQueryRecord", "archived", DmQueryRecord(db, 3) != 0);
    number("DmGetLastErr", "query archived", DmGetLastErr());
    sizes("one archived", id);
    DmRemoveRecord(db, 0);
    sizes("one removed", id);
    DmCloseDatabase(db);

    modification = 500;
    DmSetDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &modification, 0, 0, 0, 0);
    modification = 0;
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &modification, 0, 0, 0, 0);
    number("modification", "set", modification);
    modification = 600;
    modified = 0xA0000001UL;
    DmSetDatabaseInfo(0, id, 0, 0, 0, 0, &modified, 0, 0, 0, 0, 0, 0);
    DmSetDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &modification, 0, 0, 0, 0);
    modification = modified = 0;
    DmDatabaseInfo(0, id, 0, 0, 0, 0, &modified, 0, &modification, 0, 0, 0, 0);
    number("modification", "set alone", modification);
    number("modified kept", "set alone", modified == 0xA0000001UL);
    index = 9;
    DmSetDatabaseInfo(0, id, 0, 0, &index, 0, 0, 0, &modification, 0, 0, 0, 0);
    modified = 0;
    DmDatabaseInfo(0, id, 0, 0, 0, 0, &modified, 0, &modification, 0, 0, 0, 0);
    number("modification", "with the version", modification);
    number("modified kept", "with the version", modified == 0xA0000001UL);
    DmSetDatabaseInfo(0, id, 0, 0, 0, 0, 0, &modified, 0, 0, 0, 0, 0);
    DmDatabaseInfo(0, id, 0, 0, 0, 0, &modified, 0, &modification, 0, 0, 0, 0);
    number("modification", "the backup date set", modification);
    number("modified kept", "the backup date set", modified == 0xA0000001UL);
    DmDeleteDatabase(0, id);

    db = DmOpenDatabaseByTypeCreator('DATA', 'memo', dmModeReadOnly);
    number("CategoryFind", "Personal", CategoryFind(db, "Personal"));
    number("CategoryFind", "none", CategoryFind(db, "Nobody"));
    number("CategoryFind", "personal", CategoryFind(db, "personal"));
    number("CategoryFind", "empty", CategoryFind(db, ""));
    DmCloseDatabase(db);

    number("FindStrInStr", "nothing sought", FindStrInStr("some text", "", &position));
    number("position", "nothing sought", position);
    number("FindStrInStr", "nothing in nothing", FindStrInStr("", "", &position));
    number("position", "nothing in nothing", position);

    for (month = -3; month <= 20; month++) {
        if (month == 1)
            month = 13;
        probeNumber(args, month);
        number("DaysInMonth", args, DaysInMonth(month, 1998));
    }
    probeEnd();
    return 0;
}
