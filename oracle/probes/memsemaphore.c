/*
 * MemSemaphoreReserve and MemSemaphoreRelease, as a program reserves the
 * memory manager's semaphore to write into a database's record itself:
 * their answers, nested and for reading, and a record written directly
 * while reserved, read back after; then the database's modification
 * count, as direct writing leaves it.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id;
    DmOpenRef db;
    MemHandle h;
    UInt16 at = 0;
    UInt8 *p;
    UInt32 mods = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    DmCreateDatabase(0, "PLsemaphore", 'PLpb', 'DATA', false);
    id = DmFindDatabase(0, "PLsemaphore");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    h = DmNewRecord(db, &at, 4);
    p = MemHandleLock(h);
    DmSet(p, 0, 4, 'a');
    MemHandleUnlock(h);
    DmReleaseRecord(db, at, true);
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &mods, 0, 0, 0, 0);
    number("modifications", "before", (Int32)mods);

    number("MemSemaphoreReserve", "write", MemSemaphoreReserve(true));
    h = DmGetRecord(db, 0);
    p = MemHandleLock(h);
    p[1] = 'b';
    p[2] = 'c';
    MemHandleUnlock(h);
    DmReleaseRecord(db, 0, false);
    number("MemSemaphoreReserve", "write again", MemSemaphoreReserve(true));
    number("MemSemaphoreRelease", "write", MemSemaphoreRelease(true));
    number("MemSemaphoreRelease", "write again", MemSemaphoreRelease(true));
    number("MemSemaphoreReserve", "read", MemSemaphoreReserve(false));
    number("MemSemaphoreRelease", "read", MemSemaphoreRelease(false));

    h = DmQueryRecord(db, 0);
    p = MemHandleLock(h);
    probeHex(probeResult, p, 4);
    probe("record", "after", probeResult);
    MemHandleUnlock(h);
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &mods, 0, 0, 0, 0);
    number("modifications", "after", (Int32)mods);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    probeEnd();
    return 0;
}
