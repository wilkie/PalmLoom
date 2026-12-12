/*
 * SysCopyStringResource, as the Network panel calls it: the probe's own
 * string resource 1000 copied into a buffer filled with 0xAA, the
 * buffer's first 16 bytes; and the empty one 1001 so.  The strings are in
 * copystring.rcp.
 */

#include "probe.h"

static void copy(const Char *name, Int16 id)
{
    Char buffer[16];

    MemSet(buffer, sizeof buffer, 0xAA);
    SysCopyStringResource(buffer, id);
    probeHex(probeResult, buffer, sizeof buffer);
    probe("copied", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    copy("Hello there", 1000);
    copy("empty", 1001);
    probeEnd();
    return 0;
}
