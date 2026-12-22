/*
 * What DmGetLastErr gives after each Data Manager call PocketRace makes,
 * the error left first by DmOpenDatabaseByTypeCreator of a database there
 * is not: DmCreateDatabase, DmOpenDatabaseByTypeCreator of it,
 * DmOpenDatabaseInfo, DmDatabaseInfo, DmNewHandle, DmSetDatabaseInfo,
 * DmWrite, DmGetResource of a resource there is (code 1) and of one there is not,
 * DmNumRecords and DmCloseDatabase. Each answered too.
 */

#include "probe.h"

#define TYPE 'LErr'
#define CREATOR 'LErp'

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* The error DmOpenDatabaseByTypeCreator leaves of a database there is
 * not. */
static void fail(void)
{
    DmOpenRef none = DmOpenDatabaseByTypeCreator('Nope', 'Nope', dmModeReadOnly);

    if (none)
        DmCloseDatabase(none);
}

static void after(const Char *name)
{
    number("last error", name, DmGetLastErr());
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef db;
    LocalID id, appInfo;
    UInt16 card, attributes;
    MemHandle handle, resource;
    MemPtr data;
    UInt32 value = 0x12345678;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    fail();
    after("DmOpenDatabaseByTypeCreator of none");

    fail();
    err = DmCreateDatabase(0, "LastErr probe", CREATOR, TYPE, false);
    number("answer", "DmCreateDatabase", err);
    after("DmCreateDatabase");

    fail();
    db = DmOpenDatabaseByTypeCreator(TYPE, CREATOR, dmModeReadWrite);
    number("answer", "DmOpenDatabaseByTypeCreator", db != 0);
    after("DmOpenDatabaseByTypeCreator");

    fail();
    err = DmOpenDatabaseInfo(db, &id, 0, 0, &card, 0);
    number("answer", "DmOpenDatabaseInfo", err);
    after("DmOpenDatabaseInfo");

    fail();
    err = DmDatabaseInfo(card, id, 0, &attributes, 0, 0, 0, 0, 0, &appInfo, 0, 0, 0);
    number("answer", "DmDatabaseInfo", err);
    after("DmDatabaseInfo");

    fail();
    handle = DmNewHandle(db, 4);
    number("answer", "DmNewHandle", handle != 0);
    after("DmNewHandle");

    appInfo = MemHandleToLocalID(handle);
    fail();
    err = DmSetDatabaseInfo(card, id, 0, 0, 0, 0, 0, 0, 0, &appInfo, 0, 0, 0);
    number("answer", "DmSetDatabaseInfo", err);
    after("DmSetDatabaseInfo");

    data = MemHandleLock(handle);
    fail();
    err = DmWrite(data, 0, &value, 4);
    number("answer", "DmWrite", err);
    after("DmWrite");
    MemPtrUnlock(data);

    fail();
    resource = DmGetResource('code', 1);
    number("answer", "DmGetResource there is", resource != 0);
    after("DmGetResource there is");
    if (resource)
        DmReleaseResource(resource);

    fail();
    resource = DmGetResource('tAIS', 1000);
    number("answer", "DmGetResource there is not", resource != 0);
    after("DmGetResource there is not");

    resource = DmGetResource('code', 1);
    after("DmGetResource there is, after one there is not");
    if (resource)
        DmReleaseResource(resource);

    fail();
    number("answer", "DmNumRecords", DmNumRecords(db));
    after("DmNumRecords");

    fail();
    err = DmCloseDatabase(db);
    number("answer", "DmCloseDatabase", err);
    after("DmCloseDatabase");

    DmDeleteDatabase(card, id);
    probeEnd();
    return 0;
}
