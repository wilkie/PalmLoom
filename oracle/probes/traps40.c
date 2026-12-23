/*
 * Local IDs as programs of the day use them, and DmSetDatabaseInfo's
 * dates:
 *
 * * A handle from DmNewHandle, before it is any database's, as MAM
 *   locks it: MemHandleToLocalID's ID odd or even, MemLocalIDKind of it,
 *   MemLocalIDToGlobal of it the handle, MemLocalIDToLockedPtr of it what
 *   MemHandleLock gives and the lock count after, MemLocalIDToPtr of it.
 * * A record, as PIMC reads it: DmRecordInfo's chunk ID odd or even, the
 *   record's handle's ID or not, MemLocalIDKind and MemLocalIDToGlobal of
 *   it, the handle or not.
 * * A pointer from MemPtrNew: MemPtrToLocalID's ID odd or even,
 *   MemLocalIDKind and MemLocalIDToGlobal of it the pointer.
 * * DmSetDatabaseInfo of a database made, its three dates set as Palm
 *   Draw sets them: DmDatabaseInfo's dates and modification number after.
 */

#include "probe.h"

UInt32 LockCount(MemHandle h) SYS_TRAP(0xA01F);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void loose(DmOpenRef db)
{
    MemHandle h = DmNewHandle(db, 16);
    LocalID id = MemHandleToLocalID(h);
    MemPtr p, q;

    number("MemHandleToLocalID", "a new handle, odd", id & 1);
    number("MemLocalIDKind", "a new handle's", MemLocalIDKind(id));
    number("MemLocalIDToGlobal", "a new handle's, the handle", MemLocalIDToGlobal(id, 0) == h);
    p = MemLocalIDToLockedPtr(id, 0);
    number("MemLocalIDToLockedPtr", "a new handle's, locked", MemHandleLockCount(h));
    q = MemHandleLock(h);
    number("MemLocalIDToLockedPtr", "a new handle's, MemHandleLock's", p == q);
    number("MemLocalIDToPtr", "a new handle's, MemHandleLock's", MemLocalIDToPtr(id, 0) == q);
    MemHandleUnlock(h);
    MemHandleUnlock(h);
    number("MemHandleLockCount", "after both unlocked", MemHandleLockCount(h));
    MemHandleFree(h);
}

static void record(DmOpenRef db)
{
    UInt16 at = dmMaxRecordIndex;
    MemHandle h = DmNewRecord(db, &at, 8);
    LocalID chunk = 0;
    UInt32 unique;
    UInt16 attr;

    DmReleaseRecord(db, at, true);
    DmRecordInfo(db, at, &attr, &unique, &chunk);
    number("DmRecordInfo", "its chunk ID, odd", chunk & 1);
    number("DmRecordInfo", "its chunk ID, the handle's", chunk == MemHandleToLocalID(h));
    number("MemLocalIDKind", "a record's chunk ID's", MemLocalIDKind(chunk));
    number("MemLocalIDToGlobal", "a record's chunk ID's, the handle", MemLocalIDToGlobal(chunk, 0) == h);
}

static void pointer(void)
{
    MemPtr p = MemPtrNew(12);
    LocalID id = MemPtrToLocalID(p);

    number("MemPtrToLocalID", "a pointer's, odd", id & 1);
    number("MemLocalIDKind", "a pointer's", MemLocalIDKind(id));
    number("MemLocalIDToGlobal", "a pointer's, the pointer", MemLocalIDToGlobal(id, 0) == p);
    MemPtrFree(p);
}

static void dates(UInt16 card, LocalID id)
{
    UInt32 created = 1000, modified = 2000, backed = 3000, number_ = 0;
    UInt32 c = 0, m = 0, b = 0, before = 0;
    Char out[48];

    DmDatabaseInfo(card, id, 0, 0, 0, 0, 0, 0, &before, 0, 0, 0, 0);
    number("DmSetDatabaseInfo", "the dates, answer",
        DmSetDatabaseInfo(card, id, 0, 0, 0, &created, &modified, &backed, 0, 0, 0, 0, 0));
    DmDatabaseInfo(card, id, 0, 0, 0, &c, &m, &b, &number_, 0, 0, 0, 0);
    StrPrintF(out, "%lu %lu %lu", c, m, b);
    probe("DmDatabaseInfo", "dates after", out);
    number("DmDatabaseInfo", "modification number, more than before", number_ - before);
    created = 5;
    DmSetDatabaseInfo(card, id, 0, 0, 0, &created, 0, 0, 0, 0, 0, 0, 0);
    DmDatabaseInfo(card, id, 0, 0, 0, &c, &m, &b, 0, 0, 0, 0, 0);
    StrPrintF(out, "%lu %lu %lu", c, m, b);
    probe("DmDatabaseInfo", "the creation date alone set", out);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id;
    DmOpenRef db;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    DmCreateDatabase(0, "ProbeLocalIDs", 'prbe', 'DATA', false);
    id = DmFindDatabase(0, "ProbeLocalIDs");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    loose(db);
    record(db);
    pointer();
    DmCloseDatabase(db);
    dates(0, id);
    DmDeleteDatabase(0, id);
    probeEnd();
    return 0;
}
