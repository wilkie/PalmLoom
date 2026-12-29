/*
 * The dynamic heap as a program finds it, walked by its chunks' headers
 * from the first to the last: where each is from the heap's start, its
 * size with its header, its flags and the bytes over, its locks, its owner,
 * and its handle's place from the heap's start; first thing, then after a
 * chunk to move, one not to, and a form.
 */

#include "probe.h"

MemPtr MemHeapPtr(UInt16 heapID) SYS_TRAP(sysTrapMemHeapPtr);

#define MOST 80

static UInt32 heads[2][MOST][2];
static UInt32 places[2][MOST];
static UInt16 counts[2];

static void walk(UInt16 which)
{
    UInt8 *heap = MemHeapPtr(0), *at = heap + 12 + 4L * *(UInt16 *)(heap + 6);
    UInt16 n = 0;

    while ((*(UInt32 *)at & 0xFFFFFFL) && n < MOST) {
        heads[which][n][0] = ((UInt32 *)at)[0];
        heads[which][n][1] = ((UInt32 *)at)[1];
        places[which][n++] = at - heap;
        at += *(UInt32 *)at & 0xFFFFFFL;
    }
    counts[which] = n;
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void tell(const Char *when, UInt16 which)
{
    UInt16 i;

    for (i = 0; i < counts[which]; i++) {
        UInt32 first = heads[which][i][0], second = heads[which][i][1];
        UInt32 back = (second & 0xFFFFFFL) * 2;
        Char *p = next(probeResult, places[which][i]);

        p = next(p, first & 0xFFFFFFL);
        p = next(p, first >> 28);
        p = next(p, first >> 24 & 15);
        if (first >> 31) {
            StrCopy(p, "free");
        } else {
            p = next(p, second >> 28);
            p = next(p, second >> 24 & 15);
            next(p, back ? (Int32)(places[which][i] - back) : -1);
        }
        probe("chunk", when, probeResult);
    }
}

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    UInt8 *heap;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    walk(0);
    if (!probeOpen())
        return 0;
    heap = MemHeapPtr(0);
    walk(1);
    next(next(next(probeResult, *(UInt16 *)heap), *(UInt16 *)(heap + 6)), *(Int32 *)(heap + 8));
    probe("heap", "header", probeResult);
    tell("first", 0);
    tell("probe's chunk made", 1);
    probeEnd();
    return 0;
}
