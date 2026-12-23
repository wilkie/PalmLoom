/*
 * The dynamic heap's free bytes and largest free run, by
 * MemHeapFreeBytes of heap 0, after each of what a program makes first:
 * MemPtrNew of 1, 2, 3, 100 and 14,848 bytes, as ChessGenius makes and
 * then asks; MemHandleNew of 10 and its lock; the 14,848 freed, and the
 * 1. All asked before the probe opens, which makes chunks of its own.
 */

#include "probe.h"

#define STEPS 10

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char *names[STEPS] = {
        "first thing", "MemPtrNew 1", "MemPtrNew 2", "MemPtrNew 3",
        "MemPtrNew 100", "MemPtrNew 14,848", "MemHandleNew 10",
        "its lock", "14,848 freed", "1 freed",
    };
    UInt32 free[STEPS], largest[STEPS];
    MemPtr p1, p5;
    MemHandle h;
    Int16 i = 0;
    Char *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    MemHeapFreeBytes(0, &free[i], &largest[i]); i++;
    p1 = MemPtrNew(1);
    MemHeapFreeBytes(0, &free[i], &largest[i]); i++;
    MemPtrNew(2);
    MemHeapFreeBytes(0, &free[i], &largest[i]); i++;
    MemPtrNew(3);
    MemHeapFreeBytes(0, &free[i], &largest[i]); i++;
    MemPtrNew(100);
    MemHeapFreeBytes(0, &free[i], &largest[i]); i++;
    p5 = MemPtrNew(14848);
    MemHeapFreeBytes(0, &free[i], &largest[i]); i++;
    h = MemHandleNew(10);
    MemHeapFreeBytes(0, &free[i], &largest[i]); i++;
    MemHandleLock(h);
    MemHeapFreeBytes(0, &free[i], &largest[i]); i++;
    MemPtrFree(p5);
    MemHeapFreeBytes(0, &free[i], &largest[i]); i++;
    MemPtrFree(p1);
    MemHeapFreeBytes(0, &free[i], &largest[i]); i++;
    if (!probeOpen())
        return 0;
    for (i = 0; i < STEPS; i++) {
        p = probeNumber(probeResult, (Int32)free[i]);
        *p++ = ' ';
        probeNumber(p, (Int32)largest[i]);
        probe("heap 0 free largest", names[i], probeResult);
    }
    probeEnd();
    return 0;
}
