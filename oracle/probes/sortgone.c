/*
 * DmInsertionSort and DmQuickSort of databases of the probe's own with
 * deleted records among them: records of two bytes, a key and a tag, the
 * comparator their keys' difference. Some records deleted (no chunk),
 * some archived (their chunk kept), at the start, the middle and the end.
 * For each: the error, every pair the comparator is given by tag (a
 * record without data as ?), how many more modifications the database
 * counts, and the records in their order after, each by its tag of when
 * it was made, d after it where deleted and a where archived.
 */

#include "probe.h"

static Char calls[2000];
static UInt16 used;
static UInt32 ids[24];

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
        calls[used++] = a ? (Char)a[1] : '?';
        calls[used++] = b ? (Char)b[1] : '?';
        calls[used++] = ' ';
        calls[used] = 0;
    }
    if (!a || !b)
        return 0;
    return (Int16)a[0] - (Int16)b[0];
}

/* "d" deletes, "a" archives, "." keeps, record by record. */
static void sorted(const Char *name, Boolean quick, const UInt8 *keys, const Char *gone)
{
    LocalID id;
    DmOpenRef db;
    UInt16 i, k, at, count, attributes;
    MemHandle h;
    UInt8 *bytes, record[2];
    Char order[80];
    UInt32 unique, before, after;
    Err err;

    count = StrLen(gone);
    DmCreateDatabase(0, "PLsortgone", 'PLpb', 'DATA', false);
    id = DmFindDatabase(0, "PLsortgone");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 0; i < count; i++) {
        record[0] = keys[i];
        record[1] = (UInt8)('A' + i);
        at = i;
        h = DmNewRecord(db, &at, 2);
        bytes = MemHandleLock(h);
        DmWrite(bytes, 0, record, 2);
        MemHandleUnlock(h);
        DmReleaseRecord(db, at, false);
        DmRecordInfo(db, at, 0, &ids[i], 0);
    }
    for (i = 0; i < count; i++) {
        if (gone[i] == 'd')
            DmDeleteRecord(db, i);
        else if (gone[i] == 'a')
            DmArchiveRecord(db, i);
    }
    used = 0;
    calls[0] = 0;
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &before, 0, 0, 0, 0);
    err = quick ? DmQuickSort(db, compare, 0) : DmInsertionSort(db, compare, 0);
    number("sorted", name, err);
    probe("calls", name, calls);
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &after, 0, 0, 0, 0);
    number("modifications", name, (Int32)(after - before));
    at = 0;
    for (i = 0; i < DmNumRecords(db) && at + 3 < sizeof(order); i++) {
        DmRecordInfo(db, i, &attributes, &unique, 0);
        order[at] = '?';
        for (k = 0; k < count; k++)
            if (ids[k] == unique)
                order[at] = (Char)('A' + k);
        at++;
        if (attributes & dmRecAttrDelete)
            order[at++] = DmQueryRecord(db, i) ? 'a' : 'd';
        order[at++] = ' ';
    }
    order[at] = 0;
    probe("order", name, order);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt8 six[] = {3, 1, 4, 1, 5, 2};
    static const UInt8 twenty[] = {3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5, 8, 9, 7, 9, 3, 2, 3, 8, 4};
    UInt16 q;
    Char name[24];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (q = 0; q < 2; q++) {
        StrCopy(name, q ? "quick " : "insertion ");
        StrCopy(name + StrLen(name), "end");
        sorted(name, q, six, "....dd");
        StrCopy(name + StrLen(name) - 3, "middle");
        sorted(name, q, six, "..d...");
        StrCopy(name + StrLen(name) - 6, "start");
        sorted(name, q, six, "d.....");
        StrCopy(name + StrLen(name) - 5, "archived");
        sorted(name, q, six, ".a..a.");
        StrCopy(name + StrLen(name) - 8, "mixed");
        sorted(name, q, six, "a.d.d.");
        StrCopy(name + StrLen(name) - 5, "20 end");
        sorted(name, q, twenty, "..................dd");
        StrCopy(name + StrLen(name) - 6, "20 among");
        sorted(name, q, twenty, "...d....a.....d....d");
    }
    probeEnd();
    return 0;
}
