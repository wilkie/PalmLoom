/*
 * MemPtrRecoverHandle of a resource's data locked, as Flytrap asks it of
 * its song: code 1's, the handle DmGetResource gave. Of the system's tSTR
 * 10000, in the ROM, it is a fatal error on the reference, "Not a Handle",
 * and is not asked.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void recover(const Char *name, MemHandle handle)
{
    MemPtr data = MemHandleLock(handle);

    number("is its handle", name, MemPtrRecoverHandle(data) == handle);
    MemHandleUnlock(handle);
    DmReleaseResource(handle);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    recover("code 1", DmGetResource('code', 1));
    probeEnd();
    return 0;
}
