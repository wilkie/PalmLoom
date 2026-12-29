/*
 * DmQuickSort of records nearly in order, as quicksort2.c measures others:
 * 32 to 300 records of a key, i / 3, and a tag, their place before; a few
 * pairs of them, picked pseudo-randomly, exchanged first, or the last put
 * first or the first last. For each: how many times the comparator is
 * called and a hash of its pairs in order; how many more modifications
 * the database counts; and a hash of the order after, and, of 90 records
 * or fewer, the order.
 */

#include "probe.h"

static UInt32 seed, hash, calls;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static Int16 compare(void *one, void *two, Int16 other, SortRecordInfoPtr oneInfo,
                     SortRecordInfoPtr twoInfo, MemHandle appInfo)
{
    UInt16 *a = one, *b = two;

    calls++;
    hash = hash * 31 + a[1];
    hash = hash * 31 + b[1];
    return (Int16)a[0] - (Int16)b[0];
}

static void sorted(UInt16 count, UInt16 swaps, UInt16 moved)
{
    static UInt16 places[300];
    LocalID id;
    DmOpenRef db;
    UInt16 i, at, record[2];
    MemHandle h;
    UInt16 *words;
    Char args[30], tags[100], *end;
    UInt32 before, after;

    seed = count * 7UL + swaps * 1000UL;
    for (i = 0; i < count; i++)
        places[i] = i;
    for (i = 0; i < swaps; i++) {
        UInt16 a = any(count), b = any(count), was = places[a];

        places[a] = places[b];
        places[b] = was;
    }
    if (moved == 1) {
        for (i = count - 1; i; i--)
            places[i] = places[i - 1];
        places[0] = count - 1;
    } else if (moved == 2) {
        for (i = 0; i < count - 1; i++)
            places[i] = places[i + 1];
        places[count - 1] = 0;
    }
    DmCreateDatabase(0, "PLqsort3", 'PLpb', 'DATA', false);
    id = DmFindDatabase(0, "PLqsort3");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 0; i < count; i++) {
        record[0] = places[i] / 3;
        record[1] = i;
        at = i;
        h = DmNewRecord(db, &at, 4);
        words = MemHandleLock(h);
        DmWrite(words, 0, record, 4);
        MemHandleUnlock(h);
        DmReleaseRecord(db, at, false);
    }
    calls = hash = 0;
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &before, 0, 0, 0, 0);
    end = next(args, count);
    end = next(end, swaps);
    next(end, moved);
    end = next(probeResult, DmQuickSort(db, compare, 0));
    end = next(end, calls);
    end = next(end, hash);
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &after, 0, 0, 0, 0);
    next(end, after - before);
    probe("sorted", args, probeResult);
    hash = 0;
    for (i = 0; i < count; i++) {
        h = DmQueryRecord(db, i);
        words = MemHandleLock(h);
        if (count <= 90)
            tags[i] = (Char)('!' + words[1]);
        hash = hash * 31 + words[1];
        MemHandleUnlock(h);
    }
    tags[count <= 90 ? count : 0] = 0;
    next(probeResult, hash);
    probe("order hash", args, probeResult);
    probe("order", args, tags);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 sizes[] = {31, 32, 40, 64, 90, 150, 300};
    UInt16 k, swaps;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (k = 0; k < sizeof(sizes) / sizeof(sizes[0]); k++) {
        for (swaps = 1; swaps < 9; swaps += swaps)
            sorted(sizes[k], swaps, 0);
        sorted(sizes[k], 0, 1);
        sorted(sizes[k], 0, 2);
    }
    probeEnd();
    return 0;
}
