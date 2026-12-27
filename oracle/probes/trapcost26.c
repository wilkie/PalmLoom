/*
 * As trapcost, of what walks the heap and the databases:
 * MemHeapCompact of the dynamic heap and the storage heap, with no
 * handle of the probe's own in the dynamic heap, with twenty and with
 * forty, and with every other one freed; of the storage heap with
 * twenty records made; DmGetNextDatabaseByTypeCreator of none, of the
 * ROM's Memo Pad, of the Address Book's database, and of any at all,
 * with no database of the probe's own made and with one. Each 50 times,
 * and 50 of TimGetTicks for the loop's own measure. The database is
 * deleted after.
 */

#include "probe.h"

#define TIMES 50

static UInt32 before;

static void start(void)
{
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
}

static void report(const Char *name)
{
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

static void compact(const Char *what, UInt16 heap)
{
    Int16 i;
    /* Once before, for what it moves the first time. */
    MemHeapCompact(heap);
    start();
    for (i = 0; i < TIMES; i++)
        MemHeapCompact(heap);
    report(what);
}

static void next(const Char *what, UInt32 type, UInt32 creator)
{
    Int16 i;
    DmSearchStateType state;
    UInt16 card;
    LocalID id;
    start();
    for (i = 0; i < TIMES; i++)
        DmGetNextDatabaseByTypeCreator(true, &state, type, creator, false, &card, &id);
    report(what);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 i;
    MemHandle handles[40];
    DmOpenRef ref;
    UInt16 at;
    volatile UInt32 sink = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    start();
    for (i = 0; i < TIMES; i++)
        sink += TimGetTicks();
    report("TimGetTicks, 50");

    compact("MemHeapCompact of heap 0", 0);
    compact("MemHeapCompact of heap 1", 1);
    for (i = 0; i < 40; i++) {
        if (i == 20)
            compact("MemHeapCompact of heap 0, 20 handles", 0);
        handles[i] = MemHandleNew(40);
    }
    compact("MemHeapCompact of heap 0, 40 handles", 0);
    for (i = 0; i < 40; i += 2)
        MemHandleFree(handles[i]);
    compact("MemHeapCompact of heap 0, every other freed", 0);
    for (i = 1; i < 40; i += 2)
        MemHandleFree(handles[i]);
    compact("MemHeapCompact of heap 0, all freed", 0);

    next("next of none", 'PLnn', 'PLnf');
    next("next of Memo Pad", 'appl', 'memo');
    next("next of AddressDB", 'DATA', 'addr');
    next("next of any", 0, 0);
    DmCreateDatabase(0, "PLtc26", 'PLtc', 'PLdt', false);
    next("next of none, one made", 'PLnn', 'PLnf');
    next("next of the one made", 'PLdt', 'PLtc');
    next("next of Memo Pad, one made", 'appl', 'memo');

    ref = DmOpenDatabase(0, DmFindDatabase(0, "PLtc26"), dmModeReadWrite);
    for (i = 0; i < 20; i++) {
        at = dmMaxRecordIndex;
        DmNewRecord(ref, &at, 40);
        DmReleaseRecord(ref, at, true);
    }
    compact("MemHeapCompact of heap 1, 20 records", 1);
    DmCloseDatabase(ref);
    DmDeleteDatabase(0, DmFindDatabase(0, "PLtc26"));
    probeEnd();
    return 0;
}
