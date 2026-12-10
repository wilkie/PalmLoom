/*
 * Chunks of no bytes, as HotSync's Conduit Setup asks for one for an empty
 * filter table: MemHandleNew(0), whether it is made, its size, whether
 * locking it gives a pointer, and what freeing it answers; one made again,
 * resized to 4 bytes, what that answers and its size, freed. Then
 * MemPtrNew(0), whether it is made, its size, and what freeing it answers.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    MemHandle h;
    MemPtr p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    h = MemHandleNew(0);
    number("MemHandleNew", "made", h != 0);
    if (h) {
        number("MemHandleSize", "", (Int32)MemHandleSize(h));
        p = MemHandleLock(h);
        number("MemHandleLock", "a pointer", p != 0);
        MemHandleUnlock(h);
        number("MemHandleFree", "", MemHandleFree(h));
    }
    h = MemHandleNew(0);
    if (h) {
        number("MemHandleResize", "to 4", MemHandleResize(h, 4));
        number("MemHandleSize", "resized", (Int32)MemHandleSize(h));
        number("MemHandleFree", "resized", MemHandleFree(h));
    }
    p = MemPtrNew(0);
    number("MemPtrNew", "made", p != 0);
    if (p) {
        number("MemPtrSize", "", (Int32)MemPtrSize(p));
        number("MemPtrFree", "", MemPtrFree(p));
    }
    probeEnd();
    return 0;
}
