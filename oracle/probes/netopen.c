/*
 * The Net library, as the Network panel finds it: SysLibFind of
 * "Net.lib", its error and reference; NetLibOpenCount, its error and the
 * count; NetLibOpenIfCloseWait, its error, as the panel asks on launch;
 * NetLibOpenCount again.
 */

#include "probe.h"
#include <NetMgr.h>

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 ref = 0xBEEF, count = 0xBEEF;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    number("find", "error", SysLibFind("Net.lib", &ref));
    number("find", "reference", ref);
    number("count", "error", NetLibOpenCount(ref, &count));
    number("count", "count", count);
    number("close wait", "error", NetLibOpenIfCloseWait(ref));
    count = 0xBEEF;
    number("count again", "error", NetLibOpenCount(ref, &count));
    number("count again", "count", count);
    probeEnd();
    return 0;
}
