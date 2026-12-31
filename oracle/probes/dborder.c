/*
 * The order DmGetDatabase gives the databases in RAM in: their names at
 * the start; after three are made by DmCreateDatabase; after the second of
 * them is deleted; after another is made; and after the first is given
 * another name and opened, written and closed.
 */

#include "probe.h"

static void list(const Char *when)
{
    UInt16 i, count = DmNumDatabases(0);
    Char name[dmDBNameLength];
    Char *p = probeArgs;

    StrCopy(p, when);
    p += StrLen(p);
    *p++ = ' ';
    for (i = 0; i < count; i++) {
        LocalID id = DmGetDatabase(0, i);

        if (MemLocalIDKind(id) == memIDPtr && id >= 0xC00000)
            continue;
        DmDatabaseInfo(0, id, name, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        if (name[0] == 0)
            StrCopy(name, "?");
        /* The ROM's are not told: their order is dbdirectory's. */
        if (DmFindDatabase(0, name) != id)
            StrCat(name, " (not first)");
        if (id < 0xC00000 && id > 0) {
            probeNumber(p, i);
            probe("database", probeArgs, name);
        }
    }
}

static LocalID made(const Char *name)
{
    DmCreateDatabase(0, name, 'PrDO', 'Data', false);
    return DmFindDatabase(0, name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID first, second;
    DmOpenRef open;
    UInt16 at = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    list("at the start");
    first = made("Order one");
    second = made("Order two");
    made("Order three");
    list("three made");
    DmDeleteDatabase(0, second);
    list("the second deleted");
    made("Order four");
    list("a fourth made");
    DmSetDatabaseInfo(0, first, "Order 1", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    open = DmOpenDatabase(0, first, dmModeReadWrite);
    DmNewRecord(open, &at, 8);
    DmReleaseRecord(open, at, true);
    DmCloseDatabase(open);
    list("the first renamed");
    probeEnd();
    return 0;
}
