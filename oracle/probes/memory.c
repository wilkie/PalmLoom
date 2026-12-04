/*
 * The Memory Manager, as a program meets it: chunks by pointer and by
 * handle, their sizes, locks, resizing, and moving bytes.
 *
 * MemPtrRecoverHandle of a chunk that is no handle's is not asked: it is a
 * fatal error, "MemoryMgrNew.c, Line:1812, Not a Handle", on the retail ROM.
 * Nor is MemPtrCardNo, which does not come back on the retail ROM either.
 * MemPtrDataStorage is not asked: it is a trap of Palm OS 3.5's, past the
 * end of 3.0's table, and calling it there stops the device.
 *
 * No address is recorded: where a chunk is depends on everything the
 * system allocated before the probe ran. What is recorded is what holds
 * whatever came before: sizes, counts, error codes, whether two answers
 * are the same, and how far apart two chunks made one after the other are.
 *
 * * `ptr`: MemPtrNew's chunks: their size as asked, a freed chunk's place
 *   taken again, the heap. How far apart two are is not recorded: they are
 *   made from the top of the heap down, into whatever holes the system has
 *   left there (two of 3 bytes were 6544 apart).
 * * `handle`: MemHandleNew: size, lock count, the pointer a lock answers,
 *   the handle found again from it.
 * * `resize`: growing and shrinking, locked and not, and what is kept.
 * * `heap`: how many heaps, which is dynamic, a chunk too large.
 * * `bytes`: MemMove over itself both ways, MemSet's arguments, MemCmp.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* Two handles of a size, made one after the other and locked: how far the
 * second chunk is from the first, and the second handle from the first.
 * All is freed. */
static void happart(const Char *args, UInt32 size)
{
    MemHandle first = MemHandleNew(size);
    MemHandle second = MemHandleNew(size);
    Char *a = (Char *)MemHandleLock(first);
    Char *b = (Char *)MemHandleLock(second);

    number("handle apart", args, (Int32)(b - a));
    number("handle apart, the handles", args, (Int32)((Char *)second - (Char *)first));
    MemHandleUnlock(second);
    MemHandleUnlock(first);
    MemHandleFree(second);
    MemHandleFree(first);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Char *p, *q, *r;
    MemHandle h, g;
    UInt16 i;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("ptr");
    p = (Char *)MemPtrNew(1);
    number("ptr size", "1", MemPtrSize(p));
    MemPtrFree(p);
    p = (Char *)MemPtrNew(2);
    number("ptr size", "2", MemPtrSize(p));
    MemPtrFree(p);
    p = (Char *)MemPtrNew(17);
    number("ptr size", "17", MemPtrSize(p));
    number("ptr", "even address", ((UInt32)p & 1) == 0);
    number("ptr", "heap id", MemPtrHeapID(p));
    number("ptr", "free", MemPtrFree(p));
    q = (Char *)MemPtrNew(17);
    number("ptr", "a freed chunk's place is taken again", q == p);
    MemPtrFree(q);

    probeNote("handle");
    h = MemHandleNew(10);
    number("handle", "size", MemHandleSize(h));
    number("handle", "lock count, new", MemHandleLockCount(h));
    number("handle", "heap id", MemHandleHeapID(h));
    number("handle", "data storage", MemHandleDataStorage(h));
    p = (Char *)MemHandleLock(h);
    number("handle", "lock count, locked", MemHandleLockCount(h));
    q = (Char *)MemHandleLock(h);
    number("handle", "locked twice, the same pointer", p == q);
    number("handle", "lock count, locked twice", MemHandleLockCount(h));
    number("handle", "the pointer is what the handle holds", *(Char **)h == p);
    number("handle", "recovered from its pointer", MemPtrRecoverHandle(p) == h);
    number("handle", "ptr size of its pointer", MemPtrSize(p));
    number("handle", "unlock", MemHandleUnlock(h));
    number("handle", "ptr unlock", MemPtrUnlock(p));
    number("handle", "lock count, unlocked twice", MemHandleLockCount(h));
    number("handle", "the handle is even", ((UInt32)h & 1) == 0);
    number("handle", "free", MemHandleFree(h));
    happart("1", 1);
    happart("2", 2);
    happart("16", 16);

    probeNote("resize");
    h = MemHandleNew(8);
    p = (Char *)MemHandleLock(h);
    for (i = 0; i < 8; i++)
        p[i] = (Char)('a' + i);
    MemHandleUnlock(h);
    number("resize", "8 to 4", MemHandleResize(h, 4));
    number("resize", "8 to 4, its size", MemHandleSize(h));
    number("resize", "4 to 6", MemHandleResize(h, 6));
    number("resize", "4 to 6, its size", MemHandleSize(h));
    p = (Char *)MemHandleLock(h);
    probeHex(probeResult, (const UInt8 *)p, 4);
    probe("resize", "the first 4 bytes, kept", probeResult);
    g = MemHandleNew(8);
    q = (Char *)MemHandleLock(g);
    err = MemHandleResize(h, 200);
    number("resize", "locked, a chunk after it, 6 to 200", err);
    number("resize", "locked, a chunk after it, its size", MemHandleSize(h));
    number("resize", "locked, shrunk to 2", MemHandleResize(h, 2));
    number("resize", "locked, shrunk, its size", MemHandleSize(h));
    number("resize", "locked, shrunk, the same pointer", *(Char **)h == p);
    MemHandleUnlock(h);
    err = MemHandleResize(h, 200);
    number("resize", "unlocked, a chunk after it, 2 to 200", err);
    number("resize", "unlocked, its size", MemHandleSize(h));
    r = (Char *)MemHandleLock(h);
    probeHex(probeResult, (const UInt8 *)r, 2);
    probe("resize", "moved or not, the first 2 bytes", probeResult);
    MemHandleUnlock(h);
    MemHandleUnlock(g);
    MemHandleFree(g);
    MemHandleFree(h);
    p = (Char *)MemPtrNew(8);
    q = (Char *)MemPtrNew(8);
    number("resize", "a pointer, a chunk after it, 8 to 200", MemPtrResize(p, 200));
    number("resize", "a pointer, 8 to 4", MemPtrResize(p, 4));
    number("resize", "a pointer, its size", MemPtrSize(p));
    MemPtrFree(q);
    MemPtrFree(p);

    probeNote("heap");
    number("heap", "heaps on card 0", MemNumHeaps(0));
    number("heap", "cards", MemNumCards());
    number("heap", "heap 0 is dynamic", MemHeapDynamic(0));
    number("heap", "heap 1 is dynamic", MemHeapDynamic(1));
    number("heap", "heap 0's size", MemHeapSize(0));
    number("heap", "a pointer of a million bytes is nil", MemPtrNew(1000000L) == 0);
    number("heap", "a handle of a million bytes is nil", MemHandleNew(1000000L) == 0);

    probeNote("bytes");
    p = (Char *)MemPtrNew(16);
    for (i = 0; i < 8; i++)
        p[i] = (Char)('a' + i);
    p[8] = 0;
    number("bytes", "move, its answer", MemMove(p + 2, p, 4));
    probe("bytes", "move abcdefgh up 2, 4 bytes", p);
    for (i = 0; i < 8; i++)
        p[i] = (Char)('a' + i);
    MemMove(p, p + 2, 4);
    probe("bytes", "move abcdefgh down 2, 4 bytes", p);
    number("bytes", "set, its answer", MemSet(p, 3, 'x'));
    probe("bytes", "set 3 bytes to x", p);
    number("bytes", "cmp abc, abd", MemCmp("abc", "abd", 3));
    number("bytes", "cmp abd, abc", MemCmp("abd", "abc", 3));
    number("bytes", "cmp abc, abd, 2", MemCmp("abc", "abd", 2));
    number("bytes", "cmp 01, FF", MemCmp("\x01", "\xFF", 1));
    number("bytes", "cmp of nothing", MemCmp("a", "b", 0));
    MemPtrFree(p);

    probeEnd();
    return 0;
}
