/*
 * What is free in each RAM heap after each step: a preference of the system's
 * set, five of them, the clock set, and a program installed beside this one
 * launched and left, twice. It leaves a form open as it ends.
 */

#include "probe.h"

static void left(const Char *when)
{
    UInt32 free, max;
    UInt16 heap;
    Char args[40], result[48];

    for (heap = 0; heap < 2; heap++) {
        MemHeapFreeBytes(heap, &free, &max);
        StrPrintF(args, "%s, heap %d", when, heap);
        StrPrintF(result, "%ld %ld", free, max);
        probe("free", args, result);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmSearchStateType search;
    UInt16 card, mine, attributes, i;
    LocalID id, self, other = 0;
    UInt32 result;
    Boolean first = true;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    left("at first");
    SysCurAppDatabase(&mine, &self);
    while (!DmGetNextDatabaseByTypeCreator(first, &search, 'appl', 0, false, &card, &id)) {
        first = false;
        DmDatabaseInfo(card, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        if (id != self && !(attributes & dmHdrAttrReadOnly))
            other = id;
    }
    PrefSetPreference(prefDateFormat, dfDMYWithDots);
    left("one set");
    PrefSetPreference(prefLongDateFormat, dfDMYLongWithDot);
    PrefSetPreference(prefTimeFormat, tfColon24h);
    left("three set");
    TimSetSeconds(TimGetSeconds() + 3600);
    left("clock set");
    for (i = 1; i < 3; i++) {
        probe("pen", "tap 14 206 after 3000", "200");
        probe("pen", "tap 20 22 after 3800", "200");
        probe("pen", "tap 14 175 after 5500", "200");
        probe("pen", "tap 14 175 after 6500", "200");
        err = SysAppLaunch(0, other, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
        probeNumber(probeResult, err);
        probe("launched", "", probeResult);
        left(i == 1 ? "launched" : "launched again");
    }
    probeEnd();
    return 0;
}
