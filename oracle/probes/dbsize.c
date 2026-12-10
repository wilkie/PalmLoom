/*
 * DmDatabaseSize of databases the probe makes: one of records, empty;
 * after each of records of 1, 2, 3, 4 and 10 bytes; after an app info
 * block of 5 bytes is set; after its third record is removed. It is
 * deleted after. Then the probe's own, of resources, as it is in RAM.
 * Each time its entries, its total bytes and its data bytes.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void size(const Char *when, LocalID id)
{
    UInt32 records = 0, total = 0, data = 0;

    number("DmDatabaseSize", when, DmDatabaseSize(0, id, &records, &total, &data));
    number("records", when, (Int32)records);
    number("total bytes", when, (Int32)total);
    number("data bytes", when, (Int32)data);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 sizes[] = {1, 2, 3, 4, 10};
    static const Char *const after[] = {"1", "2", "3", "4", "10"};
    LocalID id;
    DmOpenRef db;
    UInt16 i;
    UInt16 cardNo;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    DmCreateDatabase(0, "PalmLoomRecords", 'pmlo', 'TEST', false);
    id = DmFindDatabase(0, "PalmLoomRecords");
    size("records, empty", id);
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 0; i < 5; i++) {
        UInt16 at = dmMaxRecordIndex;
        MemHandle h = DmNewRecord(db, &at, sizes[i]);

        DmReleaseRecord(db, at, true);
        if (h)
            size(after[i], id);
    }
    {
        MemHandle h = DmNewHandle(db, 5);
        LocalID info = MemHandleToLocalID(h);

        DmSetDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, 0, &info, 0, 0, 0);
        size("app info", id);
    }
    DmRemoveRecord(db, 2);
    size("third removed", id);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);

    SysCurAppDatabase(&cardNo, &id);
    size("own", id);
    probeEnd();
    return 0;
}
