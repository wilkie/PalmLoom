/*
 * DmQuickSort past ten records, as quicksort.c measures ten: databases of
 * the probe's own of 11 to 93 records of two bytes, a key and a tag, the
 * comparator their keys' difference. The keys: (i * 7 + 3) mod 5, ties
 * among them, at each size; all equal, rising and falling at 40; and
 * (i * 13 + 5) mod 11 at 64 and 93. For each: every pair the comparator
 * is given, by tag, in order; how many more modifications the database
 * counts; then the tags in their order after.
 */

#include "probe.h"

static Char calls[4000];
static UInt16 used;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Int16 compare(void *one, void *two, Int16 other, SortRecordInfoPtr oneInfo,
                     SortRecordInfoPtr twoInfo, MemHandle appInfo)
{
    UInt8 *a = one, *b = two;

    if (used + 3 < sizeof(calls)) {
        calls[used++] = (Char)a[1];
        calls[used++] = (Char)b[1];
        calls[used++] = ' ';
        calls[used] = 0;
    }
    return (Int16)a[0] - (Int16)b[0];
}

static void sorted(UInt16 count, UInt16 pattern)
{
    LocalID id;
    DmOpenRef db;
    UInt16 i, at;
    MemHandle h;
    UInt8 *bytes, record[2];
    Char args[12], tags[112], *end;
    Err err;
    UInt32 before, after;

    DmCreateDatabase(0, "PLqsort2", 'PLpb', 'DATA', false);
    id = DmFindDatabase(0, "PLqsort2");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 0; i < count; i++) {
        if (pattern == 0)
            record[0] = (UInt8)((i * 7 + 3) % 5);
        else if (pattern == 1)
            record[0] = 1;
        else if (pattern == 2)
            record[0] = (UInt8)i;
        else if (pattern == 3)
            record[0] = (UInt8)(count - i);
        else
            record[0] = (UInt8)((i * 13 + 5) % 11);
        record[1] = (UInt8)('!' + i);
        at = i;
        h = DmNewRecord(db, &at, 2);
        bytes = MemHandleLock(h);
        DmWrite(bytes, 0, record, 2);
        MemHandleUnlock(h);
        DmReleaseRecord(db, at, false);
    }
    used = 0;
    calls[0] = 0;
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &before, 0, 0, 0, 0);
    end = probeNumber(args, count);
    *end++ = ' ';
    probeNumber(end, pattern);
    err = DmQuickSort(db, compare, 0);
    number("sorted", args, err);
    probe("calls", args, calls);
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &after, 0, 0, 0, 0);
    number("modifications", args, (Int32)(after - before));
    for (i = 0; i < DmNumRecords(db); i++) {
        h = DmQueryRecord(db, i);
        bytes = MemHandleLock(h);
        tags[i] = (Char)bytes[1];
        MemHandleUnlock(h);
    }
    tags[i] = 0;
    probe("order", args, tags);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 sizes[] = {11, 12, 13, 14, 20, 26, 27, 38, 39, 40, 41, 52, 64, 80, 93};
    UInt16 k;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (k = 0; k < sizeof(sizes) / sizeof(sizes[0]); k++)
        sorted(sizes[k], 0);
    sorted(40, 1);
    sorted(40, 2);
    sorted(40, 3);
    sorted(64, 4);
    sorted(93, 4);
    probeEnd();
    return 0;
}
