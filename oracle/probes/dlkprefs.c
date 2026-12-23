/*
 * What DlkGetSyncInfo leaves in the Unsaved Preferences: each resource's
 * type, ID, size and bytes before it and after, and after a second call,
 * and DmDatabaseInfo's modification number of the database each time.
 */

#include "probe.h"

Err SyncInfo(UInt32 *succ, UInt32 *last, void *state, Char *name, Char *log, Int32 *len) SYS_TRAP(0xA2A9);

static void list(const Char *when)
{
    LocalID id = DmFindDatabase(0, "Unsaved Preferences");
    DmOpenRef db;
    UInt16 i, n, resID;
    UInt32 type, modification, size;
    MemHandle h;
    UInt8 *p;
    Char args[40], *out;

    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &modification, 0, 0, 0, 0);
    probeNumber(probeResult, (Int32)modification);
    probe("modification", when, probeResult);
    db = DmOpenDatabase(0, id, dmModeReadOnly);
    n = DmNumResources(db);
    for (i = 0; i < n; i++) {
        DmResourceInfo(db, i, &type, &resID, 0);
        h = DmGetResourceIndex(db, i);
        size = MemHandleSize(h);
        p = MemHandleLock(h);
        StrPrintF(probeResult, "%c%c%c%c %d %ld ", (Char)(type >> 24), (Char)(type >> 16),
            (Char)(type >> 8), (Char)type, resID, size);
        out = probeResult + StrLen(probeResult);
        probeHex(out, p, (UInt16)(size < 60 ? size : 60));
        MemHandleUnlock(h);
        StrPrintF(args, "%s %d", when, i);
        probe("resource", args, probeResult);
    }
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Char user[42];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    list("before");
    SyncInfo(0, 0, 0, user, 0, 0);
    list("after");
    SyncInfo(0, 0, 0, 0, 0, 0);
    list("again");
    probeEnd();
    return 0;
}
