/*
 * Calls given what is not there: records and resources past a database's
 * last, a deleted record resized, a category past the sixteenth and those
 * of a database with no app info, a heap and a card there are none of, a
 * macro and a string of no such name; and
 * TimGetAlarm with an alarm set. The fatal errors some end in are caught.
 */

#include "alerts.h"
#include <AlarmMgr.h>
#include <Category.h>
#include <Graffiti.h>
#include <SysUtils.h>

extern UInt32 timGetAlarm(void) SYS_TRAP(sysTrapTimGetAlarm);
extern MemPtr heapPtr(UInt16 heap) SYS_TRAP(sysTrapMemHeapPtr);

static DmOpenRef made(const Char *name, Boolean resources)
{
    DmCreateDatabase(0, name, 'PLpb', 'DATA', resources);
    return DmOpenDatabase(0, DmFindDatabase(0, name), dmModeReadWrite);
}

static void records(void)
{
    DmOpenRef db = made("PLpast", false);
    UInt16 i, at;
    Char name[40];

    for (i = 0; i < 3; i++) {
        at = dmMaxRecordIndex;
        DmNewRecord(db, &at, 4 + i);
        DmReleaseRecord(db, at, true);
    }
    ALERTS("DmMoveRecord", "0 to 3", DmMoveRecord(db, 0, 3));
    ALERTS("DmMoveRecord", "0 to 4", DmMoveRecord(db, 0, 4));
    ALERTS("DmMoveRecord", "3 to 0", DmMoveRecord(db, 3, 0));
    for (i = 0; i < 3; i++)
        ALERTS("size", "of a record after", MemHandleSize(DmQueryRecord(db, i)));
    DmDeleteRecord(db, 1);
    ALERTS("DmResizeRecord", "deleted", DmResizeRecord(db, 1, 20) != 0);
    ALERTS("DmGetLastErr", "", DmGetLastErr());
    ALERTS("DmResizeRecord", "past the end", DmResizeRecord(db, 9, 20) != 0);
    ALERTS("DmGetLastErr", "", DmGetLastErr());
    StrCopy(name, "as it was");
    ALERTS("CategoryGetName", "no app info", (CategoryGetName(db, 1, name), 0));
    probe("CategoryGetName", "the name", name);
    ALERTS("CategorySetName", "no app info", (CategorySetName(db, 1, "One"), 0));
    ALERTS("CategoryGetName", "16", (CategoryGetName(db, 16, name), 0));
    DmCloseDatabase(db);
    DmDeleteDatabase(0, DmFindDatabase(0, "PLpast"));
}

static void resources(void)
{
    DmOpenRef db = made("PLpastR", true);
    DmResType type = 0;
    DmResID id = 0;
    LocalID chunk = 0;
    Char args[8];
    UInt16 i;

    DmReleaseResource(DmNewResource(db, 'aaaa', 1000, 6));
    DmReleaseResource(DmNewResource(db, 'aaaa', 1001, 8));
    for (i = 0; i < 4; i++) {
        probeNumber(args, i);
        ALERTS("DmQueryRecord of resources", args, (UInt32)DmQueryRecord(db, i) & 0xFFFF);
        ALERTS("DmGetLastErr", "", DmGetLastErr());
    }
    ALERTS("DmResourceInfo", "2 of 2", DmResourceInfo(db, 2, &type, &id, &chunk));
    ALERTS("DmResourceInfo", "its id after", id);
    ALERTS("DmRemoveResource", "2 of 2", DmRemoveResource(db, 2));
    ALERTS("DmNumResources", "after", DmNumResources(db));
    DmCloseDatabase(db);
    DmDeleteDatabase(0, DmFindDatabase(0, "PLpastR"));
}

static void others(void)
{
    Char text[64];
    UInt16 length = 30, card;
    LocalID self;
    UInt32 now;

    ALERTS("GrfGetMacro", "none of the name", GrfGetMacro("zzqq", (UInt8 *)text, &length));
    ALERTS("GrfGetMacro", "its length after", length);
    ALERTS("SysCopyStringResource", "none", (SysCopyStringResource(text, 29999), 0));
    SysCurAppDatabase(&card, &self);
    now = TimGetSeconds();
    ALERTS("AlmSetAlarm", "in 1000 seconds", AlmSetAlarm(card, self, 1, now + 1000, true));
    ALERTS("TimGetAlarm", "less now", timGetAlarm() - now);
    AlmSetAlarm(card, self, 0, 0, true);
    ALERTS("TimGetAlarm", "taken away", timGetAlarm());
    ALERTS("MemHeapID", "0 of card 1", MemHeapID(1, 0));
    ALERTS("MemHeapID", "9 of card 0", MemHeapID(0, 9));
    ALERTS("MemNumHeaps", "of card 1", MemNumHeaps(1));
    ALERTS("MemHeapDynamic", "9", MemHeapDynamic(9));
    ALERTS("MemHeapFlags", "9", MemHeapFlags(9));
    ALERTS("MemHeapSize", "9", MemHeapSize(9));
    ALERTS("MemHeapPtr", "9", heapPtr(9));
    ALERTS("MemHeapCheck", "9", MemHeapCheck(9));
    ALERTS("MemHeapCompact", "9", MemHeapCompact(9));
    ALERTS("MemHeapFreeByOwnerID", "9", MemHeapFreeByOwnerID(9, 1));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    alertsOpen();
    records();
    resources();
    others();
    alertsClose();
    probeEnd();
    return 0;
}
