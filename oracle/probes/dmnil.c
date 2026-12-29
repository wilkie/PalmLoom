/*
 * DmQueryRecord of no database, nil, as a program asks whose database did
 * not open: what it answers of several indexes, and the last error.
 */

#include "probe.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 indexes[] = {0, 1, 2, 3, 10, 100, 1000, 65535};
    UInt16 i;
    Char args[12], *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (i = 0; i < sizeof(indexes) / sizeof(indexes[0]); i++) {
        MemHandle record;

        DmFindDatabase(0, "No such database");
        record = DmQueryRecord(0, indexes[i]);
        probeNumber(args, indexes[i]);
        p = probeNumber(probeResult, record != 0);
        *p++ = ' ';
        probeNumber(p, DmGetLastErr());
        probe("DmQueryRecord", args, probeResult);
    }
    probeEnd();
    return 0;
}
