/*
 * More calls given what is not there, their fatal errors caught: a
 * record past a database's last; the resources of a database of records; a
 * database, a preference, a feature and a library there are none of; and
 * nil for a handle and for a pointer.
 */

#include "alerts.h"
#include <Preferences.h>
#include <FeatureMgr.h>
#include <SysUtils.h>
#include <SystemMgr.h>

static void databases(void)
{
    DmOpenRef db;
    LocalID id;
    UInt16 at = 0;
    DmResType type;
    DmResID resource;
    LocalID chunk;

    DmCreateDatabase(0, "PLpastF", 'PLpb', 'DATA', false);
    id = DmFindDatabase(0, "PLpastF");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    ALERTS("DmReleaseRecord", "past", DmReleaseRecord(db, 0, true));
    ALERTS("DmRemoveRecord", "past", DmRemoveRecord(db, 0));
    ALERTS("DmDeleteRecord", "past", DmDeleteRecord(db, 0));
    ALERTS("DmArchiveRecord", "past", DmArchiveRecord(db, 0));
    ALERTS("DmGetRecord", "past", DmGetRecord(db, 0) != 0);
    ALERTS("DmGetLastErr", "", DmGetLastErr());
    ALERTS("DmDetachRecord", "past", DmDetachRecord(db, 0, 0));
    ALERTS("DmRecordInfo", "past", DmRecordInfo(db, 0, &at, 0, 0));
    ALERTS("DmSetRecordInfo", "past", DmSetRecordInfo(db, 0, &at, 0));
    ALERTS("DmNumResources", "of records", DmNumResources(db));
    ALERTS("DmFindResource", "of records", DmFindResource(db, 'aaaa', 1, 0));
    ALERTS("DmFindResourceType", "of records", DmFindResourceType(db, 'aaaa', 0));
    ALERTS("DmResourceInfo", "of records", DmResourceInfo(db, 0, &type, &resource, &chunk));
    ALERTS("DmNewResource", "of records", DmNewResource(db, 'aaaa', 1, 4) != 0);
    ALERTS("DmGetLastErr", "", DmGetLastErr());
    ALERTS("DmRemoveResource", "of records", DmRemoveResource(db, 0));
    ALERTS("DmGetResourceIndex", "of records", DmGetResourceIndex(db, 0) != 0);
    ALERTS("DmSetResourceInfo", "of records", DmSetResourceInfo(db, 0, &type, &resource));
    ALERTS("DmDetachResource", "of records", DmDetachResource(db, 0, 0));
    ALERTS("DmDeleteDatabase", "open", DmDeleteDatabase(0, id));
    ALERTS("DmDatabaseInfo", "of nought", DmDatabaseInfo(0, 0, 0, &at, 0, 0, 0, 0, 0, 0, 0, 0, 0));
    ALERTS("DmSetDatabaseInfo", "of nought", DmSetDatabaseInfo(0, 0, 0, &at, 0, 0, 0, 0, 0, 0, 0, 0, 0));
    ALERTS("DmDatabaseSize", "of nought", DmDatabaseSize(0, 0, 0, 0, 0));
    ALERTS("DmDeleteDatabase", "of nought", DmDeleteDatabase(0, 0));
    ALERTS("DmOpenDatabase", "of nought", DmOpenDatabase(0, 0, dmModeReadOnly) != 0);
    ALERTS("DmGetLastErr", "", DmGetLastErr());
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    ALERTS("DmGetResource", "none", DmGetResource('aaaa', 1) != 0);
    ALERTS("DmGetLastErr", "", DmGetLastErr());
    ALERTS("DmReleaseResource", "nil", DmReleaseResource(0));
}

static void others(void)
{
    UInt16 size = 8;
    UInt32 value = 7;
    MemPtr p = MemPtrNew(10);
    MemHandle h = MemHandleNew(10);
    MemPtr locked;

    ALERTS("PrefGetAppPreferences", "none", PrefGetAppPreferences('zzqq', 1, &value, &size, true));
    ALERTS("PrefGetAppPreferences", "its size after", size);
    ALERTS("FtrGet", "none", FtrGet('zzqq', 1, &value));
    ALERTS("FtrUnregister", "none", FtrUnregister('zzqq', 1));
    ALERTS("SysLibFind", "none", SysLibFind("No such.lib", &size));
    ALERTS("SysLibRemove", "99", SysLibRemove(99));
    ALERTS("MemHandleLock", "nil", MemHandleLock(0) != 0);
    ALERTS("MemHandleUnlock", "nil", MemHandleUnlock(0));
    ALERTS("MemHandleUnlock", "one not locked", MemHandleUnlock(h));
    locked = MemHandleLock(h);
    MemHandleUnlock(h);
    ALERTS("MemPtrUnlock", "one not locked", MemPtrUnlock(locked));
    ALERTS("MemHandleLockCount", "nil", MemHandleLockCount(0));
    ALERTS("MemHandleResize", "nil", MemHandleResize(0, 10));
    ALERTS("MemPtrResize", "nil", MemPtrResize(0, 10));
    ALERTS("MemHandleHeapID", "nil", MemHandleHeapID(0));
    ALERTS("MemPtrHeapID", "nil", MemPtrHeapID(0));
    ALERTS("MemHandleSetOwner", "nil", (MemHandleSetOwner(0, 0), 0));
    ALERTS("MemPtrSetOwner", "nil", (MemPtrSetOwner(0, 0), 0));
    ALERTS("MemHandleToLocalID", "nil", MemHandleToLocalID(0));
    ALERTS("MemLocalIDToGlobal", "nought", MemLocalIDToGlobal(0, 0) != 0);
    ALERTS("MemLocalIDToLockedPtr", "nought", MemLocalIDToLockedPtr(0, 0) != 0);
    ALERTS("MemHandleSize", "nil", MemHandleSize(0));
    ALERTS("MemHandleFree", "nil", MemHandleFree(0));
    ALERTS("MemPtrSize", "nil", MemPtrSize(0));
    ALERTS("MemPtrFree", "nil", MemPtrFree(0));
    ALERTS("MemPtrUnlock", "nil", MemPtrUnlock(0));
    ALERTS("MemPtrRecoverHandle", "nil", MemPtrRecoverHandle(0) != 0);
    ALERTS("MemPtrResize", "bigger", MemPtrResize(p, 20));
    ALERTS("MemHandleNew", "of nought", MemHandleNew(0) != 0);
    ALERTS("MemPtrNew", "of nought", MemPtrNew(0) != 0);
    ALERTS("MemHandleNew", "of 70000", MemHandleNew(70000) != 0);
    ALERTS("MemMove", "nothing to nil", MemMove(0, "a", 0));
    ALERTS("MemSet", "nothing to nil", MemSet(0, 0, 0));
    ALERTS("MemMove", "to nil", MemMove(0, "a", 1));
    ALERTS("MemSet", "nil", MemSet(0, 1, 0));
    MemHandleFree(h);
    MemPtrFree(p);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    alertsOpen();
    databases();
    others();
    alertsClose();
    probeEnd();
    return 0;
}
