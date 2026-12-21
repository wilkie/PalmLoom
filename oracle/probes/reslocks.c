/*
 * The lock counts of a program's own resources, by MemHandleLockCount:
 * its code 0 and 1, its data 0 and pref 0, as DmGet1Resource gives
 * them, the program running; then pref 0 locked once, twice, and
 * unlocked twice; and DmGetResource's handle of code 1 the same as
 * DmGet1Resource's.
 */

#include "probe.h"

static void count(const Char *args, MemHandle h)
{
    if (h == NULL) {
        probe("count", args, "nil");
        return;
    }
    probeNumber(probeResult, MemHandleLockCount(h));
    probe("count", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    MemHandle code0, code1, data0, pref0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    code0 = DmGet1Resource('code', 0);
    code1 = DmGet1Resource('code', 1);
    data0 = DmGet1Resource('data', 0);
    pref0 = DmGet1Resource('pref', 0);
    count("code 0", code0);
    count("code 1", code1);
    count("data 0", data0);
    count("pref 0", pref0);
    probe("same", "code 1", DmGetResource('code', 1) == code1 ? "yes" : "no");
    MemHandleLock(pref0);
    count("pref 0 locked", pref0);
    MemHandleLock(pref0);
    count("pref 0 locked twice", pref0);
    MemHandleUnlock(pref0);
    count("pref 0 unlocked", pref0);
    MemHandleUnlock(pref0);
    count("pref 0 unlocked twice", pref0);
    DmReleaseResource(pref0);
    DmReleaseResource(data0);
    DmReleaseResource(code1);
    DmReleaseResource(code0);

    probeEnd();
    return 0;
}
