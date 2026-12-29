/*
 * The ROM's databases opened to write, as DataBase opens one, and to read;
 * the resources of each and of the program's own counted, as Maze Wars
 * counts its own; and the last error after each. What DmResourceInfo says of
 * some, and the program's own database opened again, to write.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void told(const Char *name, DmOpenRef db, UInt16 index)
{
    UInt32 type = 0;
    UInt16 id = 0;
    LocalID chunk = 0;
    Char *p;

    p = probeNumber(probeResult, DmResourceInfo(db, index, &type, &id, &chunk));
    *p++ = ' ';
    p = probeHex(p, (UInt8 *)&type, 4);
    *p++ = ' ';
    p = probeNumber(p, id);
    *p++ = ' ';
    p = probeNumber(p, chunk != 0);
    probe("DmResourceInfo", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 modes[] = {1, 2, 3, 7};
    static const Char *const names[] = {"Memo Pad", "Graffiti ShortCuts "};
    DmOpenRef db;
    Char args[40];
    UInt16 i, n;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (n = 0; n < 1; n++) {
        LocalID id = DmFindDatabase(0, names[n]);

        for (i = 0; i < 4; i++) {
            StrPrintF(args, "%s, %d", names[n], modes[i]);
            db = DmOpenDatabase(0, id, modes[i]);
            number("opened", args, db != 0);
            number("error", args, db ? 0 : DmGetLastErr());
            if (db) {
                number("resources", args, DmNumResources(db));
                number("code 1 at", args, DmFindResource(db, 'code', 1, 0));
                number("none at", args, DmFindResource(db, 'code', 99, 0));
                told(args, db, 0);
                told(args, db, 1);
                number("close", args, DmCloseDatabase(db));
            }
        }
    }
    db = DmNextOpenResDatabase(0);
    number("own", "opened", db != 0);
    number("own", "resources more than 2", DmNumResources(db) > 2);
    n = DmFindResource(db, 'code', 1, 0);
    number("own", "code 1 found", n != 0xFFFF);
    number("own", "code 1 by its place", DmGetResourceIndex(db, n) == DmGetResource('code', 1));
    number("own", "past the last", DmGetResourceIndex(db, DmNumResources(db)) == 0);
    told("own, code 1", db, n);
    {
        UInt16 card;
        LocalID self;

        SysCurAppDatabase(&card, &self);
        db = DmOpenDatabase(0, self, dmModeReadWrite);
        number("own, to write", "opened", db != 0);
        number("own, to write", "error", db ? 0 : DmGetLastErr());
        if (db) {
            number("own, to write", "code 1 where it was", DmFindResource(db, 'code', 1, 0) == n);
            number("own, to write", "close", DmCloseDatabase(db));
        }
        {
            UInt32 type, creator;

            DmDatabaseInfo(0, self, 0, 0, 0, 0, 0, 0, 0, 0, 0, &type, &creator);
            db = DmOpenDatabaseByTypeCreator(type, creator, dmModeReadOnly);
            number("own, by type", "opened", db != 0);
            if (db) {
                number("own, by type", "code 1 where it was", DmFindResource(db, 'code', 1, 0) == n);
                DmCloseDatabase(db);
            }
        }
    }
    probeEnd();
    return 0;
}
