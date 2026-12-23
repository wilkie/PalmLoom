/*
 * The storage heap's handles as records are made past its table of
 * pointers, as Power Converter Pro makes some two hundred: 400 records of
 * four bytes in a database made, and each record's handle that is not
 * four bytes past the one before: its number, and how far it is from the
 * one before, and MemPtrSize of the chunk it would be in with a table
 * header of six bytes before it, the handle's top bit cleared; the storage heap's free bytes before
 * the records, after some of the first, after them all, and after the
 * 400 are deleted again.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id;
    DmOpenRef db;
    UInt16 i, at;
    UInt32 free, max;
    MemHandle h, last = 0;
    Char args[24];
    UInt16 heap = 1;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    DmCreateDatabase(0, "ProbeHandles", 'prbe', 'DATA', false);
    id = DmFindDatabase(0, "ProbeHandles");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    MemHeapFreeBytes(heap, &free, &max);
    number("MemHeapFreeBytes", "before", free);
    for (i = 0; i < 400; i++) {
        at = dmMaxRecordIndex;
        h = DmNewRecord(db, &at, 4);
        if (!h) {
            number("DmNewRecord", "failed at", i);
            break;
        }
        DmReleaseRecord(db, at, true);
        if (i == 0 || i == 1 || i == 9 || i == 31 || i == 63 || i == 99 || i == 127 || i == 143) {
            MemHeapFreeBytes(heap, &free, &max);
            StrPrintF(args, "after record %d", i);
            number("MemHeapFreeBytes", args, free);
        }
        if (last && (UInt32)h - (UInt32)last != 4) {
            StrPrintF(args, "record %d", i);
            number("handle apart", args, (Int32)((UInt32)h - (UInt32)last));
            MemHeapFreeBytes(heap, &free, &max);
            StrPrintF(args, "after record %d", i);
            number("MemHeapFreeBytes", args, free);
            StrPrintF(args, "record %d's table", i);
            number("MemPtrSize", args, MemPtrSize((UInt8 *)((UInt32)h & 0x7FFFFFFF) - 6));
        }
        last = h;
    }
    MemHeapFreeBytes(heap, &free, &max);
    number("MemHeapFreeBytes", "after", free);
    while (DmNumRecords(db) > 0)
        DmRemoveRecord(db, 0);
    MemHeapFreeBytes(heap, &free, &max);
    number("MemHeapFreeBytes", "all removed", free);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    MemHeapFreeBytes(heap, &free, &max);
    number("MemHeapFreeBytes", "deleted", free);
    probeEnd();
    return 0;
}
