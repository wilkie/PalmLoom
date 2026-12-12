/*
 * What a database made takes of the storage heap: its free bytes and
 * largest run by MemHeapFreeBytes before; after DmCreateDatabase of one
 * of resources, with its attributes, DmNumResources and DmDatabaseSize;
 * after one of records, the same; after a record of 10 bytes added to
 * it; then after each deleted, the records' first.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void heap(const Char *when)
{
    UInt32 free = 0, largest = 0;

    MemHeapFreeBytes(1, &free, &largest);
    number("free", when, (Int32)free);
    number("largest", when, (Int32)largest);
}

static void size(const Char *name)
{
    LocalID id = DmFindDatabase(0, name);
    UInt32 entries = 0, total = 0, data = 0;
    UInt16 attributes = 0;

    DmDatabaseInfo(0, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    DmDatabaseSize(0, id, &entries, &total, &data);
    number("attributes", name, attributes);
    number("entries", name, (Int32)entries);
    number("total", name, (Int32)total);
    number("data", name, (Int32)data);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef ref;
    UInt16 at = dmMaxRecordIndex;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    heap("before");
    number("made", "Rsrc", DmCreateDatabase(0, "Rsrc", 'PLvc', 'appl', true));
    heap("resources made");
    size("Rsrc");
    ref = DmOpenDatabase(0, DmFindDatabase(0, "Rsrc"), dmModeReadOnly);
    number("resources", "Rsrc", DmNumResources(ref));
    DmCloseDatabase(ref);
    number("made", "Recs", DmCreateDatabase(0, "Recs", 'PLvc', 'DATA', false));
    heap("records made");
    size("Recs");
    ref = DmOpenDatabase(0, DmFindDatabase(0, "Recs"), dmModeReadWrite);
    DmReleaseRecord(ref, at, DmNewRecord(ref, &at, 10) != 0);
    DmCloseDatabase(ref);
    heap("record added");
    size("Recs");
    number("deleted", "Recs", DmDeleteDatabase(0, DmFindDatabase(0, "Recs")));
    heap("records deleted");
    number("deleted", "Rsrc", DmDeleteDatabase(0, DmFindDatabase(0, "Rsrc")));
    heap("resources deleted");
    probeEnd();
    return 0;
}
