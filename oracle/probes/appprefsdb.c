/*
 * PrefSetAppPreferences as the preferences' databases keep it: the
 * storage heap's free bytes before; a preference of 3 bytes, version 2,
 * creator 'PLpa' ID 1, set unsaved; the free bytes after; one of 'PLpa'
 * ID 0 of 1 byte; one of 'addr' ID 1 of 2; then 'PLpa' ID 1 set again,
 * 5 bytes, version 3; the free bytes after each. Then each database,
 * unsaved and saved, by PrefOpenPreferenceDB: its modification number,
 * and each resource's type, ID, size and bytes. Then one set saved, and
 * the saved database so; then PrefGetAppPreferences of each, its version
 * and size.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void heap(const Char *when)
{
    UInt32 free = 0, largest = 0;

    MemHeapFreeBytes(1, &free, &largest);
    number("free", when, (Int32)free);
}

static void list(Boolean saved, const Char *which)
{
    DmOpenRef ref = PrefOpenPreferenceDB(saved);
    LocalID id = 0;
    UInt32 modification = 0;
    UInt16 n, i;

    DmOpenDatabaseInfo(ref, &id, 0, 0, 0, 0);
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &modification, 0, 0, 0, 0);
    number("modification", which, (Int32)modification);
    n = DmNumResources(ref);
    number("resources", which, n);
    for (i = 0; i < n; i++) {
        DmResType type = 0;
        DmResID resID = 0;
        MemHandle h;
        Char args[24], *q;

        StrCopy(args, which);
        StrCat(args, " ");
        probeNumber(args + StrLen(args), i);
        DmResourceInfo(ref, i, &type, &resID, 0);
        probeResult[0] = (Char)(type >> 24);
        probeResult[1] = (Char)(type >> 16);
        probeResult[2] = (Char)(type >> 8);
        probeResult[3] = (Char)type;
        probeResult[4] = 0;
        probe("type", args, probeResult);
        number("id", args, resID);
        h = DmGetResourceIndex(ref, i);
        if (h) {
            UInt8 *bytes = MemHandleLock(h);
            UInt16 k, size = (UInt16)MemHandleSize(h);

            number("size", args, size);
            if (type == 'PLpa' || (type == 'addr' && resID == 1)) {
                q = probeResult;
                for (k = 0; k < size; k++) {
                    *q++ = "0123456789ABCDEF"[bytes[k] >> 4];
                    *q++ = "0123456789ABCDEF"[bytes[k] & 15];
                }
                *q = 0;
                probe("bytes", args, probeResult);
            }
            MemHandleUnlock(h);
            DmReleaseResource(h);
        }
    }
    DmCloseDatabase(ref);
}

static void get(UInt32 creator, UInt16 id, Boolean saved, const Char *which)
{
    UInt8 bytes[8];
    UInt16 size = sizeof(bytes);

    number("version", which, PrefGetAppPreferences(creator, id, bytes, &size, saved));
    number("size", which, size);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt8 data[5] = {0x11, 0x22, 0x33, 0x44, 0x55};

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    heap("before");
    PrefSetAppPreferences('PLpa', 1, 2, data, 3, false);
    heap("PLpa 1");
    PrefSetAppPreferences('PLpa', 0, 1, data, 1, false);
    heap("PLpa 0");
    PrefSetAppPreferences('addr', 1, 1, data, 2, false);
    heap("addr 1");
    PrefSetAppPreferences('PLpa', 1, 3, data, 5, false);
    heap("PLpa 1 again");
    list(false, "unsaved");
    PrefSetAppPreferences('PLpa', 1, 4, data, 4, true);
    heap("PLpa 1 saved");
    list(true, "saved");
    get('PLpa', 1, false, "PLpa 1 unsaved");
    get('PLpa', 1, true, "PLpa 1 saved");
    get('PLpa', 0, false, "PLpa 0 unsaved");
    get('PLpa', 0, true, "PLpa 0 saved");
    probeEnd();
    return 0;
}
