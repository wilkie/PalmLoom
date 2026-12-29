/*
 * 400 memory manager calls in a pseudo-random order, seed 1, on up to
 * ninety chunks, movable and not: made, freed, locked, unlocked, resized,
 * filled, moved and compared, and the heap compacted; each call, what it
 * answers, and after it the chunk's size, locks and place from the first
 * chunk's, and the heap's free bytes and largest free chunk.
 */

#include "probe.h"

#define CHUNKS 90

static UInt32 seed = 1UL;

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

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static Char args[60];
    MemHandle handles[CHUNKS];
    MemPtr pointers[CHUNKS];
    UInt8 locks[CHUNKS];
    UInt16 step;
    Char *base;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    MemSet(handles, sizeof handles, 0);
    MemSet(pointers, sizeof pointers, 0);
    MemSet(locks, sizeof locks, 0);
    base = MemPtrNew(10);
    for (step = 0; step < 400; step++) {
        UInt16 which = any(CHUNKS), other = any(CHUNKS), call = step < 150 ? 3 : any(20);
        UInt32 size = 1 + any(300), most, left;
        Int32 answer = -1;
        const Char *name = "nothing";
        MemHandle h = handles[which];
        MemPtr ptr = pointers[which];
        Char *p = args;

        p = next(p, step);
        p = next(p, which);
        p = next(p, other);
        next(p, size);
        if (!h && !ptr) {
            if (call < 14) {
                name = "MemHandleNew";
                h = handles[which] = MemHandleNew(size);
                answer = h != NULL;
                locks[which] = 0;
            } else {
                name = "MemPtrNew";
                ptr = pointers[which] = MemPtrNew(size);
                answer = ptr != NULL;
            }
        } else if (ptr) {
            switch (call % 5) {
            case 0:
            case 1:
                name = "MemPtrFree";
                answer = MemPtrFree(ptr);
                ptr = pointers[which] = NULL;
                break;
            case 2:
                name = "MemPtrResize";
                answer = MemPtrResize(ptr, size);
                break;
            case 3:
                name = "MemSet";
                MemSet(ptr, MemPtrSize(ptr), (UInt8)size);
                break;
            default:
                name = "MemPtrSize";
                answer = MemPtrSize(ptr);
            }
        } else {
            switch (call) {
            case 0:
            case 1:
            case 2:
                name = "MemHandleFree";
                answer = MemHandleFree(h);
                h = handles[which] = NULL;
                break;
            case 3:
            case 4:
            case 5:
            case 6:
                name = "MemHandleLock";
                if (locks[which] < 13) {
                    MemHandleLock(h);
                    locks[which]++;
                }
                break;
            case 7:
            case 8:
            case 9:
            case 10:
                name = "MemHandleUnlock";
                if (locks[which]) {
                    answer = MemHandleUnlock(h);
                    locks[which]--;
                }
                break;
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
                name = "MemHandleResize";
                answer = MemHandleResize(h, size);
                break;
            case 16:
                name = "MemHeapCompact";
                answer = MemHeapCompact(0);
                break;
            case 17:
                name = "MemHandleSetOwner";
                answer = MemHandleSetOwner(h, 0);
                break;
            case 18:
                name = "MemHeapScramble";
                answer = MemHeapCheck(0);
                break;
            default:
                name = "MemMove";
                if (handles[other] && other != which) {
                    UInt32 a = MemHandleSize(h), b = MemHandleSize(handles[other]);

                    MemMove(MemHandleLock(h), MemHandleLock(handles[other]), a < b ? a : b);
                    MemHandleUnlock(h);
                    MemHandleUnlock(handles[other]);
                }
            }
        }
        p = next(probeResult, answer);
        if (h) {
            Char *at = MemHandleLock(h);

            p = next(p, MemHandleSize(h));
            p = next(p, MemHandleLockCount(h));
            p = next(p, at - base);
            MemHandleUnlock(h);
        } else if (ptr) {
            p = next(p, MemPtrSize(ptr));
            p = next(p, (Char *)ptr - base);
        }
        answer = MemHeapFreeBytes(0, &left, &most);
        *p++ = '|';
        p = next(p, answer);
        p = next(p, left);
        next(p, most);
        probe(name, args, probeResult);
    }
    probeEnd();
    return 0;
}
