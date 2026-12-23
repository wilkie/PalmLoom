/*
 * The dynamic heap's free runs as a program finds them first thing, by
 * MemHeapFreeBytes of heap 0: its free bytes and largest run, then that
 * run taken whole by MemPtrNew of its size less a chunk's header, or of
 * 60,000 where that is more, a chunk being under 64K, and again, until the largest is under 16 bytes or 24 are taken; the size
 * each MemPtrNew was given, the first that made a chunk of 8, 10 and 12
 * less than the run. All asked, and the chunks freed, before the probe
 * opens.
 */

#include "probe.h"

#define MOST 24

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 free[MOST + 1], largest[MOST + 1], asked[MOST];
    MemPtr taken[MOST];
    Int16 n = 0, i;
    Char *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    for (;;) {
        MemHeapFreeBytes(0, &free[n], &largest[n]);
        if (n == MOST || largest[n] < 16)
            break;
        asked[n] = 0;
        for (i = 8; i <= 12; i += 2) {
            UInt32 size = largest[n] - i > 60000 ? 60000 : largest[n] - i;

            taken[n] = MemPtrNew(size);
            if (taken[n]) {
                asked[n] = size;
                break;
            }
        }
        if (!asked[n])
            break;
        n++;
    }
    for (i = 0; i < n; i++)
        MemPtrFree(taken[i]);
    if (!probeOpen())
        return 0;
    for (i = 0; i <= n; i++) {
        p = probeNumber(probeResult, (Int32)free[i]);
        *p++ = ' ';
        p = probeNumber(p, (Int32)largest[i]);
        if (i < n) {
            *p++ = ' ';
            probeNumber(p, (Int32)asked[i]);
        }
        probe("heap 0 free largest asked", i == 0 ? "first thing" : "then", probeResult);
    }
    probeEnd();
    return 0;
}
