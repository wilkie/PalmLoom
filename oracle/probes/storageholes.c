/*
 * The storage heap's small free runs as a probe starts: its free bytes
 * not in its largest run, then forty chunks of
 * two bytes made by MemChunkNew in heap 1, to move, each the storage
 * heap's free bytes it took by MemHeapFreeBytes, then freed by
 * MemHandleFree, last first; forty of four bytes the same. Then a
 * database of records made, forty of two bytes by DmNewHandle the same,
 * and the database deleted, the free bytes after each.
 */

#include "probe.h"

#define COUNT 40

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static UInt32 heapFree(void)
{
    UInt32 free = 0, largest = 0;

    MemHeapFreeBytes(1, &free, &largest);
    return free;
}

static void pass(UInt32 size, const Char *what)
{
    MemHandle made[COUNT];
    UInt32 before, after = heapFree();
    UInt16 i;
    Char name[16];

    for (i = 0; i < COUNT; i++) {
        before = after;
        made[i] = (MemHandle)MemChunkNew(1, size, 0);
        after = heapFree();
        StrCopy(name, what);
        StrIToA(name + StrLen(name), i);
        number("taken", name, made[i] ? (Int32)(before - after) : -1);
    }
    for (i = COUNT; i > 0; i--)
        if (made[i - 1])
            MemHandleFree(made[i - 1]);
    StrCopy(name, what);
    StrCat(name, "freed");
    number("free", name, (Int32)heapFree());
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef ref;
    MemHandle made[COUNT];
    UInt32 before, after;
    UInt16 i;
    Char name[8];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    before = heapFree();
    number("free", "before", (Int32)before);
    {
        UInt32 free = 0, largest = 0;
        MemHeapFreeBytes(1, &free, &largest);
        number("not largest", "before", (Int32)(free - largest));
    }
    pass(2, "two ");
    pass(4, "four ");
    before = heapFree();
    DmCreateDatabase(0, "Holes", 'PLvc', 'DATA', false);
    ref = DmOpenDatabase(0, DmFindDatabase(0, "Holes"), dmModeReadWrite);
    after = heapFree();
    number("taken", "made", (Int32)(before - after));
    for (i = 0; i < COUNT; i++) {
        before = after;
        made[i] = DmNewHandle(ref, 2);
        after = heapFree();
        StrIToA(name, i);
        number("taken", name, made[i] ? (Int32)(before - after) : -1);
    }
    for (i = COUNT; i > 0; i--)
        if (made[i - 1])
            MemHandleFree(made[i - 1]);
    number("free", "freed", (Int32)heapFree());
    DmCloseDatabase(ref);
    DmDeleteDatabase(0, DmFindDatabase(0, "Holes"));
    number("free", "deleted", (Int32)heapFree());
    probeEnd();
    return 0;
}
