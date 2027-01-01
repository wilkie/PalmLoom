/*
 * What each data manager call that succeeds leaves of the last error:
 * before every one a resource there is none of is asked for, which leaves
 * dmErrResourceNotFound, and DmGetLastErr is asked after it.
 */

#include "probe.h"

#define AFTER(name, call)                             \
    do {                                              \
        DmGetResource('none', 1);                     \
        call;                                         \
        probeNumber(probeResult, DmGetLastErr());     \
        probe("DmGetLastErr", name, probeResult);     \
    } while (0)

static Int16 compare(void *a, void *b, Int16 other, SortRecordInfoPtr aInfo, SortRecordInfoPtr bInfo, MemHandle appInfo)
{
    return (Int16)*(UInt8 *)a - (Int16)*(UInt8 *)b;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id, other, found;
    DmOpenRef db, resources;
    DmSearchStateType state;
    MemHandle h = NULL;
    UInt16 at = 0, attr = 0, card, mode, index;
    UInt32 uid = 0, n, total, data, type = 'zooB';
    UInt8 key = 7;
    void *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    AFTER("nothing", (void)0);
    AFTER("DmCreateDatabase", DmCreateDatabase(0, "Last one", 'lerr', 'data', false));
    AFTER("DmFindDatabase", id = DmFindDatabase(0, "Last one"));
    AFTER("DmFindDatabase of the ROM's", found = DmFindDatabase(0, "Memo Pad"));
    AFTER("DmFindDatabase of none", found = DmFindDatabase(0, "Nobody's"));
    AFTER("DmGetDatabase", found = DmGetDatabase(0, 0));
    AFTER("DmNumDatabases", n = DmNumDatabases(0));
    AFTER("DmOpenDatabase", db = DmOpenDatabase(0, id, dmModeReadWrite));
    AFTER("DmOpenDatabaseInfo", DmOpenDatabaseInfo(db, &found, NULL, &mode, &card, NULL));
    AFTER("DmDatabaseInfo", DmDatabaseInfo(0, id, NULL, &attr, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL));
    AFTER("DmDatabaseSize", DmDatabaseSize(0, id, &n, &total, &data));
    AFTER("DmNextOpenDatabase", DmNextOpenDatabase(NULL));
    AFTER("DmNumRecords", n = DmNumRecords(db));
    AFTER("DmNewRecord", h = DmNewRecord(db, &at, 10));
    DmSet(MemHandleLock(h), 0, 10, 7);
    MemHandleUnlock(h);
    AFTER("DmReleaseRecord", DmReleaseRecord(db, 0, true));
    AFTER("DmNumRecords of one", n = DmNumRecords(db));
    AFTER("DmGetRecord", h = DmGetRecord(db, 0));
    DmReleaseRecord(db, 0, true);
    AFTER("DmQueryRecord", h = DmQueryRecord(db, 0));
    p = MemHandleLock(h);
    AFTER("DmWrite", DmWrite(p, 0, "ab", 2));
    AFTER("DmSet", DmSet(p, 0, 2, 7));
    AFTER("DmStrCopy", DmStrCopy(p, 4, "abc"));
    AFTER("DmWriteCheck", DmWriteCheck(p, 0, 2));
    MemHandleUnlock(h);
    attr = 1;
    AFTER("DmRecordInfo", DmRecordInfo(db, 0, &attr, &uid, NULL));
    AFTER("DmSetRecordInfo", DmSetRecordInfo(db, 0, &attr, NULL));
    AFTER("DmFindRecordByID", DmFindRecordByID(db, uid, &index));
    AFTER("DmResizeRecord", DmResizeRecord(db, 0, 20));
    AFTER("DmQuickSort of one", DmQuickSort(db, compare, 0));
    AFTER("DmInsertionSort of one", DmInsertionSort(db, compare, 0));
    at = 1;
    h = DmNewRecord(db, &at, 8);
    DmSet(MemHandleLock(h), 0, 8, 3);
    MemHandleUnlock(h);
    DmReleaseRecord(db, 1, true);
    AFTER("DmMoveRecord", DmMoveRecord(db, 0, 2));
    AFTER("DmQuickSort", DmQuickSort(db, compare, 0));
    AFTER("DmInsertionSort", DmInsertionSort(db, compare, 0));
    AFTER("DmFindSortPosition", DmFindSortPosition(db, &key, NULL, compare, 0));
    key = 1;
    AFTER("DmFindSortPosition before all", DmFindSortPosition(db, &key, NULL, compare, 0));
    key = 9;
    AFTER("DmFindSortPosition after all", DmFindSortPosition(db, &key, NULL, compare, 0));
    key = 3;
    AFTER("DmFindSortPosition after the first", DmFindSortPosition(db, &key, NULL, compare, 0));
    AFTER("DmNumRecordsInCategory", DmNumRecordsInCategory(db, dmAllCategories));
    AFTER("DmPositionInCategory", DmPositionInCategory(db, 1, dmAllCategories));
    index = 0;
    AFTER("DmSeekRecordInCategory", DmSeekRecordInCategory(db, &index, 1, dmSeekForward, dmAllCategories));
    index = 0;
    AFTER("DmQueryNextInCategory", DmQueryNextInCategory(db, &index, dmAllCategories));
    index = 2;
    AFTER("DmQueryNextInCategory past", DmQueryNextInCategory(db, &index, dmAllCategories));
    AFTER("DmMoveCategory", DmMoveCategory(db, 2, 1, true));
    AFTER("DmDetachRecord", DmDetachRecord(db, 0, &h));
    at = 0;
    AFTER("DmAttachRecord", DmAttachRecord(db, &at, h, NULL));
    AFTER("DmNewHandle", h = DmNewHandle(db, 30));
    MemHandleFree(h);
    AFTER("DmDeleteRecord", DmDeleteRecord(db, 1));
    key = 3;
    AFTER("DmFindSortPosition to a deleted", DmFindSortPosition(db, &key, NULL, compare, 0));
    AFTER("DmQuickSort with a deleted", DmQuickSort(db, compare, 0));
    DmDeleteRecord(db, 0);
    AFTER("DmQuickSort of deleted", DmQuickSort(db, compare, 0));
    AFTER("DmInsertionSort of deleted", DmInsertionSort(db, compare, 0));
    AFTER("DmRemoveRecord", DmRemoveRecord(db, 0));
    DmRemoveRecord(db, 0);
    AFTER("DmFindSortPosition of none", DmFindSortPosition(db, &key, NULL, compare, 0));
    AFTER("DmResetRecordStates", DmResetRecordStates(db));
    AFTER("DmCloseDatabase", DmCloseDatabase(db));
    AFTER("DmOpenDatabaseByTypeCreator", db = DmOpenDatabaseByTypeCreator('data', 'lerr', dmModeReadOnly));
    DmCloseDatabase(db);
    AFTER("DmGetNextDatabaseByTypeCreator", DmGetNextDatabaseByTypeCreator(true, &state, 'data', 'lerr', false, &card, &found));
    AFTER("DmSetDatabaseInfo", DmSetDatabaseInfo(0, id, "Last two", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL));
    AFTER("DmDeleteDatabase", DmDeleteDatabase(0, id));

    DmCreateDatabase(0, "Last resources", 'lerr', 'rsrc', true);
    other = DmFindDatabase(0, "Last resources");
    resources = DmOpenDatabase(0, other, dmModeReadWrite);
    AFTER("DmNewResource", h = DmNewResource(resources, 'zooA', 1, 10));
    AFTER("DmReleaseResource", DmReleaseResource(h));
    AFTER("DmGetResourceIndex", h = DmGetResourceIndex(resources, 0));
    AFTER("DmResizeResource", DmResizeResource(h, 20));
    DmReleaseResource(h);
    AFTER("DmResourceInfo", DmResourceInfo(resources, 0, NULL, &index, NULL));
    AFTER("DmSetResourceInfo", DmSetResourceInfo(resources, 0, &type, NULL));
    AFTER("DmGet1Resource", h = DmGet1Resource('zooB', 1));
    DmReleaseResource(h);
    AFTER("DmRemoveResource", DmRemoveResource(resources, 0));
    DmCloseDatabase(resources);
    DmDeleteDatabase(0, other);
    probeEnd();
    return 0;
}
