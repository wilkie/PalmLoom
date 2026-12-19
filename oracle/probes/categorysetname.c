/*
 * CategorySetName: a database made, with app info of the standard
 * categories' size, all zero but category 0's name, "Alpha"; then
 * CategorySetName of category 3 as "Delta", of 0 as "Renamed", of 3 as
 * "", of 3 and then 0 as no name (NULL), of 3 again as "Again", and of
 * 5 as "Five". The app info after each: the renamed
 * categories' bits, the names, the ids and the last unique id.
 */

#include "probe.h"

#define APP_INFO 276

static DmOpenRef db;
static LocalID id;

static void dump(const Char *when)
{
    LocalID info = 0;
    MemHandle h;
    UInt8 *p;

    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, 0, &info, 0, 0, 0);
    h = MemLocalIDToGlobal(info, 0);
    p = MemHandleLock(h);
    probeHex(probeResult, p, 2);
    probe("renamed", when, probeResult);
    probeHex(probeResult, p + 2, 128);
    probe("names 0-7", when, probeResult);
    probeHex(probeResult, p + 130, 128);
    probe("names 8-15", when, probeResult);
    probeHex(probeResult, p + 258, 18);
    probe("ids", when, probeResult);
    MemHandleUnlock(h);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID info;
    MemHandle h;
    UInt8 *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    DmCreateDatabase(0, "PalmLoomScout", 'pmlo', 'TEST', false);
    id = DmFindDatabase(0, "PalmLoomScout");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    h = DmNewHandle(db, APP_INFO);
    p = MemHandleLock(h);
    DmSet(p, 0, APP_INFO, 0);
    DmWrite(p, 2, "Alpha", 6);
    MemHandleUnlock(h);
    info = MemHandleToLocalID(h);
    DmSetDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, 0, &info, 0, 0, 0);
    dump("made");
    CategorySetName(db, 3, "Delta");
    dump("delta");
    CategorySetName(db, 0, "Renamed");
    dump("renamed");
    CategorySetName(db, 3, "");
    dump("empty");
    CategorySetName(db, 3, NULL);
    dump("none");
    CategorySetName(db, 0, NULL);
    dump("none0");
    CategorySetName(db, 3, "Again");
    dump("again");
    CategorySetName(db, 5, "Five");
    dump("five");
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    probeEnd();
    return 0;
}
