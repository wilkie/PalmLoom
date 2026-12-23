/*
 * The dates DmCreateDatabase gives a database, as Alog reads its own:
 * created, modified and backed up, beside TimGetSeconds before and after;
 * the same after a record is added and released dirty, and after the
 * database is closed.
 */

#include "probe.h"

static void dates(const Char *when, LocalID id)
{
    UInt32 created, modified, backed;

    DmDatabaseInfo(0, id, 0, 0, 0, &created, &modified, &backed, 0, 0, 0, 0, 0);
    StrPrintF(probeResult, "%lu %lu %lu now %lu", created, modified, backed, TimGetSeconds());
    probe("dates", when, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id;
    DmOpenRef db;
    UInt16 at = dmMaxRecordIndex;
    MemHandle h;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    StrPrintF(probeResult, "%lu", TimGetSeconds());
    probe("now", "before", probeResult);
    DmCreateDatabase(0, "ProbeDates", 'prbe', 'DATA', false);
    id = DmFindDatabase(0, "ProbeDates");
    dates("made", id);
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    h = DmNewRecord(db, &at, 4);
    DmWrite(MemHandleLock(h), 0, "abcd", 4);
    MemHandleUnlock(h);
    DmReleaseRecord(db, at, true);
    dates("a record", id);
    DmCloseDatabase(db);
    dates("closed", id);
    DmDeleteDatabase(0, id);
    probeEnd();
    return 0;
}
