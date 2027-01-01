/*
 * Records shuffled by DmQuickSort with a comparator that answers at
 * random, from seeds of its own: the order each leaves, and how many
 * changes the database counts.
 */

#define SEED 17
#include "probe.h"

static UInt32 state;

static Int16 chance(void *a, void *b, Int16 other, SortRecordInfoPtr r1, SortRecordInfoPtr r2, MemHandle info)
{
    state = state * 1103515245UL + 12345;
    return (Int16)((state >> 16) % 3) - 1;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id;
    DmOpenRef db;
    UInt16 i, at, count, seed;
    UInt8 *p, order[56];
    MemHandle h;
    UInt32 before, after;
    Char args[16], *end;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (count = 8; count <= 52; count += 22) {
        for (seed = SEED; seed < SEED + 8; seed++) {
            end = probeNumber(args, count);
            *end++ = ' ';
            probeNumber(end, seed);
            DmCreateDatabase(0, "Shuffled", 'Prob', 'data', false);
            id = DmFindDatabase(0, "Shuffled");
            db = DmOpenDatabase(0, id, dmModeReadWrite);
            for (i = 0; i < count; i++) {
                at = i;
                h = DmNewRecord(db, &at, 2);
                p = MemHandleLock(h);
                DmSet(p, 0, 2, i);
                MemHandleUnlock(h);
                DmReleaseRecord(db, at, false);
            }
            DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &before, 0, 0, 0, 0);
            state = seed * 7919UL;
            DmQuickSort(db, chance, 0);
            DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &after, 0, 0, 0, 0);
            for (i = 0; i < count; i++) {
                h = DmQueryRecord(db, i);
                p = MemHandleLock(h);
                order[i] = *p;
                MemHandleUnlock(h);
            }
            probeHex(probeResult, order, count);
            probe("order", args, probeResult);
            probeNumber(probeResult, after - before);
            probe("changes", args, probeResult);
            DmCloseDatabase(db);
            DmDeleteDatabase(0, id);
        }
    }
    probeEnd();
    return 0;
}
