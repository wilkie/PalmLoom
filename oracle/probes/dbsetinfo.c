/*
 * DmSetDatabaseInfo and the modification number: a database made, opened,
 * its version set, its attributes set, a handle made in it and set as its
 * app info, then closed; the modification number after each. The
 * database is deleted after.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void mod(const Char *when, LocalID id)
{
    UInt32 m = 0;
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &m, 0, 0, 0, 0);
    number("modnum", when, (Int32)m);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id, info;
    UInt16 version = 3, attr = dmHdrAttrBackup;
    DmOpenRef db;
    MemHandle h;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    number("created", "", DmCreateDatabase(0, "PalmLoomScout", 'pmlo', 'TEST', false));
    id = DmFindDatabase(0, "PalmLoomScout");
    mod("made", id);
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    mod("opened", id);
    DmSetDatabaseInfo(0, id, 0, 0, &version, 0, 0, 0, 0, 0, 0, 0, 0);
    mod("version", id);
    DmSetDatabaseInfo(0, id, 0, &attr, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    mod("attributes", id);
    h = DmNewHandle(db, 64);
    mod("handle", id);
    info = MemHandleToLocalID(h);
    DmSetDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, 0, &info, 0, 0, 0);
    mod("app info", id);
    DmCloseDatabase(db);
    mod("closed", id);
    DmDeleteDatabase(0, id);
    probeEnd();
    return 0;
}
