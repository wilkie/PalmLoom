/*
 * DmDatabaseSize of each database in RAM, as the corpus's Database counts
 * them, for a program installed a resource at a time: the records, the
 * total bytes and the data's, by DmGetDatabase's order, each named.
 */

#include "probe.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 i, n;
    UInt32 records, total, data;
    LocalID id;
    Char name[dmDBNameLength];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    n = DmNumDatabases(0);
    for (i = 0; i < n; i++) {
        id = DmGetDatabase(0, i);
        if (MemLocalIDKind(id) != memIDHandle || id >= 0x100000)
            continue;
        DmDatabaseInfo(0, id, name, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        DmDatabaseSize(0, id, &records, &total, &data);
        StrPrintF(probeResult, "%ld %ld %ld", records, total, data);
        probe("DmDatabaseSize", name, probeResult);
    }
    probeEnd();
    return 0;
}
