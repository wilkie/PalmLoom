/*
 * The dynamic heap's free bytes and largest free run, by
 * MemHeapFreeBytes of heap 0, as a program finds them first thing, its
 * globals of 300 bytes made and nothing else, as Pocket Life asks them;
 * and MemNumHeaps, MemHeapDynamic and MemHeapCompact of each heap, as
 * Galax calls them. dynheap2 is the
 * same with 8000 bytes more of globals.
 */

#include "probe.h"

#ifdef MORE_GLOBALS
static Char more[MORE_GLOBALS];
#endif

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 free = 0xAAAAAAAA, largest = 0xAAAAAAAA;
    Err err;
    Char *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
#ifdef MORE_GLOBALS
    more[0] = 1;
#endif
    err = MemHeapFreeBytes(0, &free, &largest);
    if (!probeOpen())
        return 0;
    p = probeNumber(probeResult, err);
    *p++ = ' ';
    p = probeNumber(p, (Int32)free);
    *p++ = ' ';
    probeNumber(p, (Int32)largest);
    probe("heap 0 free largest", "first thing", probeResult);
    probeNumber(probeResult, MemNumHeaps(0));
    probe("MemNumHeaps", "card 0", probeResult);
    probeNumber(probeResult, MemHeapDynamic(0));
    probe("MemHeapDynamic", "heap 0", probeResult);
    probeNumber(probeResult, MemHeapDynamic(1));
    probe("MemHeapDynamic", "heap 1", probeResult);
    probeNumber(probeResult, MemHeapDynamic(2));
    probe("MemHeapDynamic", "heap 2", probeResult);
    probeNumber(probeResult, MemHeapCompact(0));
    probe("MemHeapCompact", "heap 0", probeResult);
    probeNumber(probeResult, MemHeapCompact(1));
    probe("MemHeapCompact", "heap 1", probeResult);
    probeNumber(probeResult, MemHeapCompact(2));
    probe("MemHeapCompact", "heap 2", probeResult);
    probeEnd();
    return 0;
}
