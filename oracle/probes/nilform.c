/*
 * What is asked of no form, as Maze Wars asks it before its own is active:
 * its ID, and how many objects it has. The release ROM only: the debug
 * ROM stops at the first.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    number("FrmGetFormId", "nil", FrmGetFormId(0));
    SysTaskDelay(50);
    number("FrmGetFormId", "nil, after 50 ticks", FrmGetFormId(0));
    number("FrmGetNumberOfObjects", "nil", FrmGetNumberOfObjects(0));
    probeEnd();
    return 0;
}
