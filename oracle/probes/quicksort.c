/*
 * DmQuickSort of a database of the probe's own, by a comparator of the
 * probe's: ten records of two bytes, a key and a tag, keys 3 1 2 1 3 0 5
 * 2 4 1, the comparator their keys' difference. Each call it answers is
 * recorded, the two records' tags and `other`, the first call's record
 * information and app info too; then each record after, its bytes, its
 * attributes and its ID's low twelve bits. Equal keys show whether the
 * sort keeps their order.
 */

#include "probe.h"

static Char calls[400];
static UInt16 used;
static Boolean first = true;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Int16 compare(void *one, void *two, Int16 other, SortRecordInfoPtr oneInfo,
                     SortRecordInfoPtr twoInfo, MemHandle appInfo)
{
    UInt8 *a = one, *b = two;

    if (used + 4 < sizeof(calls)) {
        calls[used++] = (Char)a[1];
        calls[used++] = (Char)b[1];
        calls[used++] = (Char)('0' + other);
        calls[used++] = ' ';
        calls[used] = 0;
    }
    if (first) {
        first = false;
        number("info one", "attributes", oneInfo->attributes);
        number("info one", "id", (oneInfo->uniqueID[1] << 8 | oneInfo->uniqueID[2]) & 0xFFF);
        number("info two", "attributes", twoInfo->attributes);
        number("info two", "id", (twoInfo->uniqueID[1] << 8 | twoInfo->uniqueID[2]) & 0xFFF);
        number("app info", "", appInfo != 0);
    }
    return (Int16)a[0] - (Int16)b[0];
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt8 records[10][2] = {{3, 'a'}, {1, 'b'}, {2, 'c'}, {1, 'd'}, {3, 'e'},
                                         {0, 'f'}, {5, 'g'}, {2, 'h'}, {4, 'i'}, {1, 'j'}};
    LocalID id;
    DmOpenRef db;
    UInt16 i, at, attr;
    UInt32 unique;
    MemHandle h;
    UInt8 *bytes;
    Char args[16];
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    err = DmCreateDatabase(0, "PLqsort", 'PLpb', 'DATA', false);
    number("create", "", err);
    id = DmFindDatabase(0, "PLqsort");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 0; i < 10; i++) {
        at = i;
        h = DmNewRecord(db, &at, 2);
        bytes = MemHandleLock(h);
        DmWrite(bytes, 0, records[i], 2);
        MemHandleUnlock(h);
        DmReleaseRecord(db, at, false);
    }
    err = DmQuickSort(db, compare, 7);
    number("sorted", "", err);
    probe("calls", "", calls);
    for (i = 0; i < DmNumRecords(db); i++) {
        StrCopy(args, "record ");
        probeNumber(args + 7, i);
        DmRecordInfo(db, i, &attr, &unique, 0);
        h = DmQueryRecord(db, i);
        bytes = MemHandleLock(h);
        number("key", args, bytes[0]);
        args[15] = 0;
        {
            Char tag[2];
            tag[0] = (Char)bytes[1];
            tag[1] = 0;
            probe("tag", args, tag);
        }
        MemHandleUnlock(h);
        number("attr", args, attr);
        number("unique", args, (Int32)(unique & 0xFFF));
    }
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    probeEnd();
    return 0;
}
