/*
 * The program's own resources renamed as it runs, as Maze Wars does: a
 * string's ID and type by DmSetResourceInfo of its database as the
 * system has it open, to read only, the errors, and what is found after;
 * the ID again of the same database opened to write, and put back. And DmNumRecords of the program's own database and of
 * one of the ROM's, as DataBase asks.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef db, memo;
    MemHandle was;
    UInt16 at, id = 1500, other = 1500, card;
    UInt32 type = 'tABC', back = 'tSTR';
    LocalID self;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    db = DmNextOpenResDatabase(0);
    was = DmGetResource('tSTR', 1000);
    at = DmFindResource(db, 'tSTR', 1000, 0);
    number("DmSetResourceInfo", "ID", DmSetResourceInfo(db, at, 0, &id));
    number("last error", "ID", DmGetLastErr());
    number("found", "new", DmFindResource(db, 'tSTR', 1500, 0) == at);
    number("found", "old", DmFindResource(db, 'tSTR', 1000, 0));
    number("got", "old", DmGetResource('tSTR', 1000) != 0);
    number("DmSetResourceInfo", "type", DmSetResourceInfo(db, at, &type, 0));
    id = 1000;
    number("DmSetResourceInfo", "back", DmSetResourceInfo(db, at, &back, &id));
    number("got", "back", DmGetResource('tSTR', 1000) == was);
    number("DmSetResourceInfo", "past the last", DmSetResourceInfo(db, DmNumResources(db), &back, &id));
    number("DmNumRecords", "own, as DmNumResources", DmNumRecords(db) == DmNumResources(db));
    SysCurAppDatabase(&card, &self);
    db = DmOpenDatabase(0, self, dmModeReadWrite);
    number("to write", "ID", DmSetResourceInfo(db, at, 0, &other));
    number("to write", "found, new", DmFindResource(db, 'tSTR', 1500, 0) == at);
    number("to write", "found, old", DmFindResource(db, 'tSTR', 1000, 0));
    number("to write", "got, new", DmGetResource('tSTR', 1500) == was);
    number("to write", "back", DmSetResourceInfo(db, at, 0, &id));
    number("to write", "got, back", DmGetResource('tSTR', 1000) == was);
    DmCloseDatabase(db);
    memo = DmOpenDatabase(0, DmFindDatabase(0, "Memo Pad"), dmModeReadOnly);
    number("DmNumRecords", "Memo Pad", DmNumRecords(memo));
    DmCloseDatabase(memo);
    probeEnd();
    return 0;
}
