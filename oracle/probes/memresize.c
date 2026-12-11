/*
 * Chunks resized to no bytes, as the Date Book shrinks its alarms' list:
 * MemPtrNew(8), MemPtrResize to nought, what that answers and the size;
 * resized again to 4, its answer and size; freed. Then MemHandleNew(8)
 * the same, and locked while of no bytes: whether a pointer is given.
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

    p = MemPtrNew(8);
    number("MemPtrNew", "8", p != 0);
    number("MemPtrResize", "pointer 0", MemPtrResize(p, 0));
    number("MemPtrSize", "pointer 0", (Int32)MemPtrSize(p));
    number("MemPtrResize", "pointer 4", MemPtrResize(p, 4));
    number("MemPtrSize", "pointer 4", (Int32)MemPtrSize(p));
    number("MemPtrFree", "pointer", MemPtrFree(p));

    h = MemHandleNew(8);
    number("MemHandleNew", "8", h != 0);
    number("MemHandleResize", "handle 0", MemHandleResize(h, 0));
    number("MemHandleSize", "handle 0", (Int32)MemHandleSize(h));
    p = MemHandleLock(h);
    number("MemHandleLock", "handle 0", p != 0);
    number("MemHandleUnlock", "handle 0", MemHandleUnlock(h));
    number("MemHandleResize", "handle 4", MemHandleResize(h, 4));
    number("MemHandleSize", "handle 4", (Int32)MemHandleSize(h));
    number("MemHandleFree", "handle", MemHandleFree(h));
    probeEnd();
    return 0;
}
