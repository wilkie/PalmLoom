/*
 * The modification number around DmInsertionSort and DmQuickSort, of a
 * database of the probe's own by a comparator of its keys: records
 * already in order (1 2 3), one moved (2 1 3), two moved (3 2 1), and
 * none. Each: the modification number before and after, and the keys
 * after.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Int16 compare(void *one, void *two, Int16 other, SortRecordInfoPtr oneInfo,
                     SortRecordInfoPtr twoInfo, MemHandle appInfo)
{
    return (Int16)((UInt8 *)one)[0] - (Int16)((UInt8 *)two)[0];
}

static UInt32 modification(LocalID id)
{
    UInt32 mod = 0;

    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &mod, 0, 0, 0, 0);
    return mod;
}

static void run(const Char *name, const UInt8 *keys, UInt16 n, Boolean quick)
{
    LocalID id;
    DmOpenRef db;
    UInt16 i, at;
    UInt32 before;
    MemHandle h;
    UInt8 *bytes;
    Char order[8];

    DmCreateDatabase(0, "PLsortmod", 'PLpb', 'DATA', false);
    id = DmFindDatabase(0, "PLsortmod");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 0; i < n; i++) {
        at = i;
        h = DmNewRecord(db, &at, 1);
        bytes = MemHandleLock(h);
        DmWrite(bytes, 0, &keys[i], 1);
        MemHandleUnlock(h);
        DmReleaseRecord(db, at, false);
    }
    before = modification(id);
    if (quick)
        DmQuickSort(db, compare, 0);
    else
        DmInsertionSort(db, compare, 0);
    number("changed by", name, (Int32)(modification(id) - before));
    for (i = 0; i < n; i++) {
        bytes = MemHandleLock(DmQueryRecord(db, i));
        order[i] = (Char)('0' + bytes[0]);
        MemHandleUnlock(DmQueryRecord(db, i));
    }
    order[n] = 0;
    probe("order", name, order);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt8 inOrder[3] = {1, 2, 3}, oneMoved[3] = {2, 1, 3}, twoMoved[3] = {3, 2, 1};

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    run("insertion in order", inOrder, 3, false);
    run("insertion one moved", oneMoved, 3, false);
    run("insertion two moved", twoMoved, 3, false);
    run("insertion none", inOrder, 0, false);
    run("quick in order", inOrder, 3, true);
    run("quick one moved", oneMoved, 3, true);
    run("quick two moved", twoMoved, 3, true);
    run("quick none", inOrder, 0, true);
    probeEnd();
    return 0;
}
