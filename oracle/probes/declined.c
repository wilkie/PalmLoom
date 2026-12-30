/*
 * Calls PalmLoom declined for want of a measurement: MemLocalIDKind and
 * MemPtrToLocalID of what is no chunk's; the program's own resource found
 * by its handle; DmResizeResource of a handle no open database has, and of
 * a database's open to read only; and the categories of a database with no
 * app info.
 */

#include "alerts.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 card, index, i;
    LocalID self, id;
    DmOpenRef db;
    MemHandle h;
    Char name[64];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    alertsOpen();
    SysCurAppDatabase(&card, &self);

    number("MemLocalIDKind", "0", MemLocalIDKind(0));
    number("MemLocalIDKind", "1", MemLocalIDKind(1));
    number("MemLocalIDKind", "0x12344", MemLocalIDKind(0x12344));
    number("MemLocalIDKind", "0x12345", MemLocalIDKind(0x12345));
    number("MemPtrToLocalID", "0x10012344", MemPtrToLocalID((MemPtr)0x10012344));
    number("MemPtrToLocalID", "0x10C12345", MemPtrToLocalID((MemPtr)0x10C12345));

    /* The program's own resources, by handle. */
    db = DmNextOpenResDatabase(0);
    h = DmGet1Resource('code', 1);
    index = DmFindResource(db, 'code', 1, 0);
    number("DmFindResource", "own, by handle, less by type", (Int32)DmFindResource(db, 0, 0, h) - index);
    DmReleaseResource(h);
    h = MemHandleNew(10);
    number("DmFindResource", "own, by no resource's", DmFindResource(db, 'code', 1, h));

    /* A handle no open database has. */
    ALERTS("DmResizeResource", "no resource's", DmResizeResource(h, 20) != 0);
    number("DmGetLastErr", "after", DmGetLastErr());
    number("its size", "after", MemHandleSize(h));
    MemHandleFree(h);

    /* One of a database open to read only. */
    DmCreateDatabase(0, "Declined Res", 'dclR', 'rsrc', true);
    id = DmFindDatabase(0, "Declined Res");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    h = DmNewResource(db, 'aaaa', 1, 10);
    DmReleaseResource(h);
    DmCloseDatabase(db);
    db = DmOpenDatabase(0, id, dmModeReadOnly);
    h = DmGetResource('aaaa', 1);
    number("DmGetResource", "read only", h != 0);
    ALERTS("DmResizeResource", "read only", DmResizeResource(h, 20) != 0);
    number("DmGetLastErr", "read only", DmGetLastErr());
    number("its size", "read only", MemHandleSize(h));
    DmReleaseResource(h);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);

    /* A database with no app info. */
    DmCreateDatabase(0, "Declined Rec", 'dclR', 'DATA', false);
    id = DmFindDatabase(0, "Declined Rec");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 0; i < sizeof name; i++)
        name[i] = 0;
    StrCopy(name, "before");
    ALERTS("CategoryGetName", "no app info", (CategoryGetName(db, 1, name), 0));
    probe("the name", "no app info", name);
    ALERTS("CategoryFind", "no app info", CategoryFind(db, "Personal"));
    ALERTS("CategorySetName", "no app info", (CategorySetName(db, 1, "Name"), 0));
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);

    alertsClose();
    probeEnd();
    return 0;
}
