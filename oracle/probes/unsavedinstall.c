/*
 * The Unsaved Preferences of a program installed a resource at a time and
 * launched (oracle/host/install.lua): its count, and each resource's type,
 * ID and size; then the same of the Saved Preferences.
 */

#include "probe.h"

static void list(const Char *name)
{
    LocalID id = DmFindDatabase(0, name);
    DmOpenRef db = DmOpenDatabase(0, id, dmModeReadOnly);
    UInt16 i, n, resID;
    UInt32 type;
    MemHandle h;
    Char args[40];

    n = DmNumResources(db);
    probeNumber(probeResult, n);
    probe(name, "resources", probeResult);
    for (i = 0; i < n; i++) {
        DmResourceInfo(db, i, &type, &resID, 0);
        h = DmGetResourceIndex(db, i);
        StrPrintF(args, "%d", i);
        StrPrintF(probeResult, "%c%c%c%c %d %ld", (Char)(type >> 24), (Char)(type >> 16),
            (Char)(type >> 8), (Char)type, resID, MemHandleSize(h));
        probe(name, args, probeResult);
    }
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    list("Unsaved Preferences");
    list("Saved Preferences");
    probeEnd();
    return 0;
}
