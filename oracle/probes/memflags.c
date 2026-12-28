/*
 * What the memory manager says of a chunk besides its size: MemPtrFlags,
 * MemHandleFlags, MemPtrOwner and MemHandleOwner, of chunks of several
 * sizes made by handle and by pointer, locked and not, of one given to the
 * system and to another owner, and of a record; of the record
 * MemPtrCardNo and MemHandleCardNo, which of a chunk of the dynamic heap
 * stop the device, "Invalid Chunk Ptr"; then
 * MemHandleResetLock and MemPtrResetLock.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void handle(const Char *name, MemHandle h)
{
    Char *p = probeNumber(probeResult, MemHandleFlags(h));

    *p++ = ' ';
    probeNumber(p, MemHandleOwner(h));
    probe("handle", name, probeResult);
}

static void pointer(const Char *name, void *at)
{
    Char *p = probeNumber(probeResult, MemPtrFlags(at));

    *p++ = ' ';
    probeNumber(p, MemPtrOwner(at));
    probe("pointer", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 sizes[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 16, 101, 1000};
    MemHandle h, record;
    void *p;
    LocalID id;
    DmOpenRef db;
    UInt16 i, at;
    Char name[16];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("sizes");
    for (i = 0; i < 12; i++) {
        probeNumber(name, sizes[i]);
        h = MemHandleNew(sizes[i]);
        handle(name, h);
        MemHandleFree(h);
        p = MemPtrNew(sizes[i]);
        pointer(name, p);
        MemPtrFree(p);
    }

    probeNote("owners");
    h = MemHandleNew(20);
    pointer("locked", MemHandleLock(h));
    handle("locked", h);
    number("set", "system", MemHandleSetOwner(h, 0));
    handle("system", h);
    number("set", "5", MemHandleSetOwner(h, 5));
    handle("owner 5", h);
    p = MemPtrNew(20);
    number("set pointer", "system", MemPtrSetOwner(p, 0));
    pointer("system", p);
    number("set pointer", "3", MemPtrSetOwner(p, 3));
    pointer("owner 3", p);
    MemPtrFree(p);

    probeNote("others");
    DmCreateDatabase(0, "PLflags", 'PLpb', 'DATA', false);
    id = DmFindDatabase(0, "PLflags");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    at = 0;
    record = DmNewRecord(db, &at, 5);
    handle("record", record);
    p = MemHandleLock(record);
    pointer("record", p);
    number("card", "record's handle", MemHandleCardNo(record));
    number("card", "record's pointer", MemPtrCardNo(p));
    MemHandleUnlock(record);
    DmReleaseRecord(db, at, true);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);

    probeNote("reset");
    MemHandleLock(h);
    MemHandleLock(h);
    number("locks", "three", MemHandleLockCount(h));
    number("reset", "handle", MemHandleResetLock(h));
    number("locks", "reset", MemHandleLockCount(h));
    number("reset", "again", MemHandleResetLock(h));
    p = MemHandleLock(h);
    MemHandleLock(h);
    number("reset", "pointer", MemPtrResetLock(p));
    number("locks", "by pointer", MemHandleLockCount(h));
    MemHandleSetOwner(h, 0);
    MemHandleFree(h);
    probeEnd();
    return 0;
}
