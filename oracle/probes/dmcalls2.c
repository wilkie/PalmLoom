/*
 * A database's records given 120 calls in a pseudo-random order, seed
 * 5: made, removed, deleted, archived, moved, detached, attached,
 * got and released, resized, written, sorted by both sorts, sought and
 * counted by category; each call, what it answers, and after it how many
 * records there are, the database's modification number and each record's
 * attributes, size and first byte.
 */

#include "probe.h"

static UInt32 seed = 5UL;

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

static Int16 compare(void *a, void *b, Int16 other, SortRecordInfoPtr aInfo, SortRecordInfoPtr bInfo, MemHandle appInfo)
{
    Int16 difference = (Int16)*(UInt8 *)a - (Int16)*(UInt8 *)b;

    return other ? -difference : difference;
}

static MemHandle held;

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static Char args[60];
    LocalID id;
    DmOpenRef db;
    UInt16 step, i;
    UInt32 firstID = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    if (DmCreateDatabase(0, "Random records", 'rndm', 'data', false))
        return 0;
    id = DmFindDatabase(0, "Random records");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (step = 0; step < 120; step++) {
        UInt16 records = DmNumRecords(db), call = any(30), at = records ? any(records) : 0, to = any(records + 1), value = any(40), category = any(4);
        UInt16 index = at, attr = 0;
        UInt32 modNum, uid = 0;
        Int32 answer = -1;
        const Char *name;
        MemHandle h = NULL;
        LocalID chunk = 0;
        Char *p = args;
        Boolean there = false;

        if (!records)
            call = 0;
        if (at < records) {
            DmRecordInfo(db, at, &attr, NULL, &chunk);
            there = chunk != 0 && !(attr & dmRecAttrDelete);
        }
        p = next(p, step);
        p = next(p, at);
        p = next(p, to);
        p = next(p, value);
        next(p, category);
        switch (call) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            name = "DmNewRecord";
            if (records >= 12) {
                name = "too many";
                break;
            }
            if (value == 0)
                index = dmMaxRecordIndex;
            else if (value & 1)
                index = to;
            h = DmNewRecord(db, &index, value + 2);
            if (h) {
                void *q = MemHandleLock(h);

                DmSet(q, 0, value + 2, (UInt8)(value * 5));
                MemHandleUnlock(h);
                attr = category;
                DmSetRecordInfo(db, index, &attr, NULL);
                DmRecordInfo(db, index, NULL, &uid, NULL);
                if (!firstID)
                    firstID = uid;
                answer = (Int32)(uid - firstID) * 100 + index;
                DmReleaseRecord(db, index, value & 1);
            }
            break;
        case 5:
            name = "DmRemoveRecord";
            answer = DmRemoveRecord(db, at);
            break;
        case 6:
        case 7:
            name = "DmDeleteRecord";
            answer = there ? DmDeleteRecord(db, at) : -2;
            break;
        case 8:
            name = "DmArchiveRecord";
            answer = there ? DmArchiveRecord(db, at) : -2;
            break;
        case 9:
        case 10:
            name = "DmMoveRecord";
            answer = DmMoveRecord(db, at, to);
            break;
        case 11:
            name = "DmDetachRecord";
            if (held || !there)
                answer = -2;
            else
                answer = DmDetachRecord(db, at, &held);
            break;
        case 12:
        case 13:
            name = "DmAttachRecord";
            if (!held) {
                answer = -2;
            } else {
                answer = DmAttachRecord(db, &index, held, NULL) * 100 + index;
                held = NULL;
            }
            break;
        case 14:
            name = "DmGetRecord";
            if (!there)
                break;
            h = DmGetRecord(db, at);
            answer = h != NULL;
            if (h)
                answer = 10 + DmReleaseRecord(db, at, value & 1);
            break;
        case 15:
            name = "DmQueryRecord";
            h = DmQueryRecord(db, at);
            answer = h ? (Int32)MemHandleSize(h) : -3;
            break;
        case 16:
            name = "DmResizeRecord";
            if (!there)
                break;
            h = DmResizeRecord(db, at, value + 2);
            answer = h ? (Int32)MemHandleSize(h) : -3;
            break;
        case 17:
            name = "DmSetRecordInfo";
            attr = ((UInt16)(value * 16) & (dmRecAttrDirty | dmRecAttrSecret)) | category;
            if (there)
                answer = DmSetRecordInfo(db, at, &attr, NULL);
            break;
        case 18:
            name = "DmQuickSort";
            answer = DmQuickSort(db, (DmComparF *)compare, value & 1);
            break;
        case 19:
            name = "DmInsertionSort";
            answer = DmInsertionSort(db, (DmComparF *)compare, value & 1);
            break;
        case 20: {
            UInt8 key[2];

            name = "DmFindSortPosition";
            key[0] = (UInt8)(value * 5);
            answer = DmFindSortPosition(db, key, NULL, (DmComparF *)compare, 0);
            break;
        }
        case 21:
            name = "DmNumRecordsInCategory";
            answer = DmNumRecordsInCategory(db, value & 8 ? dmAllCategories : category);
            break;
        case 22:
            name = "DmPositionInCategory";
            answer = DmPositionInCategory(db, at, value & 8 ? dmAllCategories : category);
            break;
        case 23:
        case 24:
            name = "DmSeekRecordInCategory";
            answer = DmSeekRecordInCategory(db, &index, value & 3, value & 4 ? dmSeekForward : dmSeekBackward,
                value & 8 ? dmAllCategories : category);
            answer = answer * 100 + index;
            break;
        case 25:
            name = "DmQueryNextInCategory";
            h = DmQueryNextInCategory(db, &index, value & 8 ? dmAllCategories : category);
            answer = (h ? (Int32)MemHandleSize(h) : -3) * 100 + index;
            break;
        case 26:
            name = "DmMoveCategory";
            answer = DmMoveCategory(db, category, value & 3, value & 4);
            break;
        case 27:
            name = value < 8 ? "DmDeleteCategory" : "DmFindRecordByID";
            if (value < 8)
                answer = DmDeleteCategory(db, category);
            else
                answer = DmFindRecordByID(db, firstID + value - 8, &index) * 100L + index;
            break;
        case 28:
            name = value < 10 ? "DmRemoveSecretRecords" : "DmResetRecordStates";
            answer = value < 10 ? DmRemoveSecretRecords(db) : DmResetRecordStates(db);
            break;
        default: {
            UInt32 count, total, data;

            name = "DmDatabaseSize";
            answer = DmDatabaseSize(0, id, &count, &total, &data);
            answer = data * 100 + count;
        }
        }
        p = next(probeResult, answer);
        *p++ = '|';
        records = DmNumRecords(db);
        p = next(p, records);
        DmDatabaseInfo(0, id, NULL, NULL, NULL, NULL, NULL, NULL, &modNum, NULL, NULL, NULL, NULL);
        p = next(p, modNum);
        for (i = 0; i < records; i++) {
            DmRecordInfo(db, i, &attr, &uid, &chunk);
            p = probeNumber(p, attr);
            *p++ = '#';
            p = probeNumber(p, uid - firstID);
            h = chunk ? DmQueryRecord(db, i) : NULL;
            if (h) {
                *p++ = ':';
                p = probeNumber(p, MemHandleSize(h));
                *p++ = ':';
                p = probeNumber(p, *(UInt8 *)MemHandleLock(h));
                MemHandleUnlock(h);
            }
            *p++ = ' ';
        }
        *p = 0;
        probe(name, args, probeResult);
    }
    if (held)
        MemHandleFree(held);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    probeEnd();
    return 0;
}
