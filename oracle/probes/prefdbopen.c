/*
 * PrefOpenPreferenceDB, unsaved then saved: whether a reference is
 * given; by DmOpenDatabaseInfo its database's name, its open count, its
 * mode, its card and whether of resources; DmFindResourceType there of the probe's creator
 * and of 'memo', and DmFindResource of 'memo' 65533; then each
 * reference closed by DmCloseDatabase, answered nought.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void open(Boolean saved, const Char *which)
{
    DmOpenRef ref = PrefOpenPreferenceDB(saved);
    LocalID id = 0;
    UInt16 count = 0, mode = 0, card = 9;
    Boolean resources = 0;
    Char name[dmDBNameLength];

    number("given", which, ref != 0);
    if (!ref)
        return;
    DmOpenDatabaseInfo(ref, &id, &count, &mode, &card, &resources);
    DmDatabaseInfo(card, id, name, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    probe("name", which, name);
    number("open count", which, count);
    number("mode", which, mode);
    number("card", which, card);
    number("resources", which, resources);
    number("find PLpb", which, (Int16)DmFindResourceType(ref, 'PLpb', 0));
    number("find memo", which, (Int16)DmFindResourceType(ref, 'memo', 0));
    number("find memo 65533", which, (Int16)DmFindResource(ref, 'memo', 65533, 0));
    number("close", which, DmCloseDatabase(ref));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    open(false, "unsaved");
    open(true, "saved");
    probeEnd();
    return 0;
}
