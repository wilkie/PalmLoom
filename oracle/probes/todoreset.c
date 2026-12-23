/*
 * The reset's ToDoDB as a program finds it: its records, each one's
 * attributes, unique ID, size and bytes; its application information
 * block's size and bytes.
 */

#include "probe.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id, info;
    DmOpenRef db;
    UInt16 i, n, attr;
    UInt32 unique, size;
    MemHandle h;
    Char args[16], *out;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    id = DmFindDatabase(0, "ToDoDB");
    db = DmOpenDatabase(0, id, dmModeReadOnly);
    n = DmNumRecords(db);
    for (i = 0; i < n; i++) {
        DmRecordInfo(db, i, &attr, &unique, 0);
        h = DmQueryRecord(db, i);
        size = h ? MemHandleSize(h) : 0;
        StrPrintF(probeResult, "%x %lx %ld ", attr, unique, size);
        out = probeResult + StrLen(probeResult);
        if (h) {
            probeHex(out, MemHandleLock(h), (UInt16)(size < 80 ? size : 80));
            MemHandleUnlock(h);
        }
        StrPrintF(args, "%d", i);
        probe("record", args, probeResult);
    }
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, 0, &info, 0, 0, 0);
    if (info) {
        MemPtr p = MemLocalIDToLockedPtr(info, 0);
        size = MemPtrSize(p);
        StrPrintF(probeResult, "%ld ", size);
        probeHex(probeResult + StrLen(probeResult), p, (UInt16)(size < 80 ? size : 80));
        MemPtrUnlock(p);
        probe("app info", "", probeResult);
    }
    DmCloseDatabase(db);
    probeEnd();
    return 0;
}
