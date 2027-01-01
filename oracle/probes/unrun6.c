/*
 * The storage full, as programs meet it: a database made, records, resources
 * and handles made of it and none of no bytes, resources grown, a record
 * attached, and a program's preference set, new and grown; each again once
 * there is room; and a locked resource grown.
 */

#include "alerts.h"

static UInt8 bytes[2000];

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* An answer, and the last error, cleared before. */
#define TOLD(function, args, call)                                                                                     \
    do {                                                                                                               \
        Char *p;                                                                                                       \
        Int32 answer;                                                                                                  \
                                                                                                                       \
        clear();                                                                                                       \
        answer = (Int32)(call);                                                                                        \
        p = probeNumber(probeResult, answer);                                                                          \
        *p++ = ' ';                                                                                                    \
        probeNumber(p, DmGetLastErr());                                                                                \
        probe(function, args, probeResult);                                                                            \
    } while (0)

static DmOpenRef filling;

/* The last error made nought. */
static void clear(void)
{
    if (filling)
        DmReleaseRecord(filling, 0, false);
}

static DmOpenRef made(const Char *name, Boolean resources)
{
    DmCreateDatabase(0, name, 'PLpr', 'full', resources);
    return DmOpenDatabase(0, DmFindDatabase(0, name), dmModeReadWrite);
}

static void tried(const Char *args, DmOpenRef resources, MemHandle first)
{
    UInt16 at = dmMaxRecordIndex, size = sizeof bytes;
    LocalID id;

    TOLD("DmCreateDatabase", args, DmCreateDatabase(0, "PLmore", 'PLpr', 'more', false));
    id = DmFindDatabase(0, "PLmore");
    number("DmFindDatabase", args, id != 0);
    TOLD("DmNewHandle", args, DmNewHandle(filling, 900) != 0);
    TOLD("DmNewHandle, 0 bytes", args, DmNewHandle(filling, 0) != 0);
    TOLD("DmNewRecord", args, DmNewRecord(filling, &at, 900) != 0);
    TOLD("DmNewResource", args, DmNewResource(resources, 'abcd', 7, 900) != 0);
    TOLD("DmNewResource, 0 bytes", args, DmNewResource(resources, 'abcd', 8, 0) != 0);
    number("DmNumResources", args, DmNumResources(resources));
    TOLD("DmResizeResource", args, DmResizeResource(first, 3000) != 0);
    number("MemHandleSize", args, MemHandleSize(first));
    PrefSetAppPreferences('PLpr', 1, 1, bytes, 900, true);
    number("PrefGetAppPreferences, new", args, PrefGetAppPreferences('PLpr', 1, bytes, &size, true));
    number("its size", args, size);
    PrefSetAppPreferences('PLpr', 2, 2, bytes, 1900, true);
    size = sizeof bytes;
    number("PrefGetAppPreferences, grown", args, PrefGetAppPreferences('PLpr', 2, bytes, &size, true));
    number("its size", args, size);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef resources;
    MemHandle first;
    UInt16 at, size;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    PrefSetAppPreferences('PLpr', 2, 1, bytes, 20, true);
    resources = made("PLres", true);
    first = DmNewResource(resources, 'abcd', 1, 20);
    filling = made("PLfill", false);
    for (size = 60000; size >= 20; size /= 2) {
        for (;;) {
            at = dmMaxRecordIndex;
            if (!DmNewRecord(filling, &at, size))
                break;
            DmReleaseRecord(filling, at, false);
        }
    }
    tried("full", resources, first);
    DmRemoveRecord(filling, 1);
    DmRemoveRecord(filling, 1);
    tried("with room", resources, first);
    alertsOpen();
    MemHandleLock(first);
    ALERTS("DmResizeResource", "locked", DmResizeResource(first, 9000) != 0);
    alertsClose();
    probeEnd();
    return 0;
}
