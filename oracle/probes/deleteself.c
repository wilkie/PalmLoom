/*
 * DmDeleteDatabase of the probe's own database, which runs: its error,
 * and whether the database is still there by DmFindDatabase.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 card = 0;
    LocalID id = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    SysCurAppDatabase(&card, &id);
    number("error", "own", DmDeleteDatabase(card, id));
    number("still there", "own", DmFindDatabase(0, "deleteself") == id);
    probeEnd();
    return 0;
}
