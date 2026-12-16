/*
 * DmSearchResource, as Galax asks it: by handle, the type and ID nought,
 * of a resource of the program's own got by DmGetResource and of one of
 * the system's; and by type and ID. The index answered, and the open
 * database given back: nil, or the first or second given (own by handle
 * first). That the first is the program's own and the second another
 * was seen by DmOpenDatabaseInfo's ID in a scout. Then MemHandleSize of
 * the resources' handles, as Galax asks it.
 */

#include "probe.h"

static DmOpenRef seen[2];

static void searched(const Char *what, DmResType type, DmResID id, MemHandle h)
{
    DmOpenRef db = (DmOpenRef)0xAAAAAAAA;
    Int16 index = DmSearchResource(type, id, h, &db);
    Char *p = probeNumber(probeResult, index);

    *p++ = ' ';
    if (db == 0)
        StrCopy(p, "nil");
    else if (db == (DmOpenRef)0xAAAAAAAA)
        StrCopy(p, "untouched");
    else {
        Int16 i;

        for (i = 0; i < 2 && seen[i] && seen[i] != db; i++)
            ;
        if (i < 2 && !seen[i])
            seen[i] = db;
        StrCopy(p, i == 0 ? "first" : i == 1 ? "second" : "third");
    }
    probe("DmSearchResource", what, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    MemHandle own, system;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    own = DmGetResource('code', 1);
    system = DmGetResource('tSTR', 10000);
    probe("got", "own code 1, system tSTR 10000",
          own && system ? "both" : "not both");
    searched("own by handle", 0, 0, own);
    searched("system by handle", 0, 0, system);
    searched("own by type and ID", 'code', 1, 0);
    searched("system by type and ID", 'tSTR', 10000, 0);
    searched("none by type and ID", 'zzzz', 1, 0);
    probeNumber(probeResult, (Int32)MemHandleSize(system));
    probe("MemHandleSize", "system tSTR 10000", probeResult);
    probe("MemHandleSize", "own code 1, as its pointer's size",
          MemHandleSize(own) == MemPtrSize(MemHandleLock(own)) ? "same" : "not");
    MemHandleUnlock(own);
    DmReleaseResource(own);
    DmReleaseResource(system);
    probeEnd();
    return 0;
}
