/*
 * Another program installed, asked of by the program that runs: found by
 * type and creator, its database's information and size, opened, its
 * resources counted and got; launched without globals by the system's
 * commands and by one of no one's, what each answers; then the first hard
 * button given to it and pressed.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void launched(LocalID id, UInt16 cmd)
{
    UInt32 result = 0x1234, block[8];
    Char args[16];
    UInt16 i;

    for (i = 0; i < 8; i++)
        block[i] = 0;
    probeNumber(args, cmd);
    number("SysAppLaunch", args, SysAppLaunch(0, id, 0, cmd, (MemPtr)block, &result));
    number("answered", args, result);
}

static void asked(LocalID id)
{
    Char name[32];
    UInt16 attributes = 0, version = 0, card = 9, index;
    UInt32 backed = 0, number_ = 0, type = 0, creator = 0;
    UInt32 records = 0, total = 0, data = 0;
    LocalID info = 1, sort = 1;
    DmOpenRef db;
    MemHandle h;

    number("DmDatabaseInfo", "", DmDatabaseInfo(0, id, name, &attributes, &version, 0, 0,
                                              &backed, &number_, &info, &sort, &type, &creator));
    probe("name", "", name);
    number("attributes", "", attributes);
    number("version", "", version);
    number("backed up", "", backed);
    number("modification number", "", number_);
    number("app info", "", info != 0);
    number("sort info", "", sort != 0);
    number("type", "", type);
    number("creator", "", creator);
    number("DmDatabaseSize", "", DmDatabaseSize(0, id, &records, &total, &data));
    number("entries", "", records);
    number("total bytes", "", total);
    number("data bytes", "", data);
    number("found by name", "", DmFindDatabase(0, name) == id);
    db = DmOpenDatabaseByTypeCreator(type, creator, dmModeReadOnly);
    number("opened by type and creator", "", db != 0);
    if (db) {
        number("DmNumResources", "", DmNumResources(db));
        number("DmFindResource code 1", "", DmFindResource(db, 'code', 1, 0));
        number("DmFindResourceType tFRM 0", "", DmFindResourceType(db, 'tFRM', 0));
        h = DmGet1Resource('code', 1);
        number("DmGet1Resource code 1", "", h ? MemHandleSize(h) : -1);
        if (h)
            DmReleaseResource(h);
        h = DmGetResource('tFRM', 1000);
        number("DmGetResource tFRM 1000", "", h ? MemHandleSize(h) : -1);
        if (h)
            DmReleaseResource(h);
        number("DmCloseDatabase", "", DmCloseDatabase(db));
    }
    number("DmDeleteDatabase of none such", "", DmFindDatabase(0, "none such"));
    for (index = 0; index < DmNumDatabases(0); index++)
        if (DmGetDatabase(0, index) == id)
            break;
    number("its place in the card's", "", index);
    (void)card;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmSearchStateType search;
    UInt16 card, own, attributes, n = 0;
    LocalID id, self, other = 0;
    UInt32 creator;
    EventType e;
    Boolean latest;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    SysCurAppDatabase(&own, &self);
    for (latest = 0; latest < 2; latest++) {
        for (n = 0, err = DmGetNextDatabaseByTypeCreator(true, &search, 'appl', 0, latest, &card, &id); !err;
             err = DmGetNextDatabaseByTypeCreator(false, &search, 'appl', 0, latest, &card, &id), n++) {
            DmDatabaseInfo(card, id, probeResult, &attributes, 0, 0, 0, 0, 0, 0, 0, 0, 0);
            if (id != self && !(attributes & dmHdrAttrReadOnly)) {
                other = id;
                number("the other's place", latest ? "latest" : "any", n);
            }
            if (id == self)
                number("the probe's place", latest ? "latest" : "any", n);
        }
        number("applications", latest ? "latest" : "any", n);
    }
    asked(other);
    launched(other, sysAppLaunchCmdSyncNotify);
    launched(other, sysAppLaunchCmdTimeChange);
    launched(other, sysAppLaunchCmdSystemReset);
    launched(other, sysAppLaunchCmdSaveData);
    launched(other, 0x8001);
    DmDatabaseInfo(0, other, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, &creator);
    PrefSetPreference(prefHard1CharAppCreator, creator);
    probe("button", "press 1 after 500", "300");
    for (n = 0; n < 12; n++) {
        EvtGetEvent(&e, 20);
        if (e.eType == nilEvent)
            continue;
        number("event", "", e.eType * 1000L + (e.eType == keyDownEvent ? e.data.keyDown.chr : 0));
        SysHandleEvent(&e);
    }
    probeEnd();
    return 0;
}
