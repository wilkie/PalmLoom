/*
 * DmQueryRecord of a database of resources, the program's own, as DataBase
 * asks when its list's first is opened: of the first, of one past the
 * last, and the last error after each. A record's entry is 8 bytes and a
 * resource's 10, so the first is read of the first resource's type.
 */

#include "probe.h"

static void hex(const Char *function, const Char *args, UInt32 value)
{
    probeHex(probeResult, (UInt8 *)&value, 4);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef db;
    MemHandle h;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    db = DmNextOpenResDatabase(0);
    h = DmQueryRecord(db, DmNumRecords(db));
    hex("DmQueryRecord", "past the last", (UInt32)h);
    hex("last error", "past the last", DmGetLastErr());
    h = DmQueryRecord(db, 0);
    hex("DmQueryRecord", "0", (UInt32)h);
    hex("last error", "0", DmGetLastErr());
    probeEnd();
    return 0;
}
