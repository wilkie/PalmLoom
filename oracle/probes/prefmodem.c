/*
 * The Modem panel of Preferences: launched, pictured, its settings read
 * from the unsaved preferences' database; the Speed popup, pictured;
 * 28,800 bps, pictured; Rotary, pictured; then Applications, which stops
 * it (oracle/host/record.lua). Then the unsaved preferences' resources in
 * order, and the modem's settings there, `psys` 7, by their bytes: the
 * system's, which the panel writes. The clock is set to midnight first,
 * as for the other panels. Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void ask(Int16 x, Int16 y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    if (after) {
        StrCopy(p, " after ");
        probeNumber(p + 7, after);
    }
    probeNumber(probeResult, 200);
    probe("pen", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID app;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    app = DmFindDatabase(0, "Modem");
    if (!app) {
        probeEnd();
        return 0;
    }

    TimSetSeconds(0xB0D08D00);
    probeNote("launch");
    pictureLater("launch", 2000);
    ask(75, 40, 2500);
    pictureLater("speed", 3500);
    ask(75, 60, 4000);
    pictureLater("chosen", 5000);
    ask(130, 128, 5500);
    pictureLater("rotary", 6500);
    ask(14, 175, 7000);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    {
        DmOpenRef ref = PrefOpenPreferenceDB(false);
        UInt16 n = DmNumResources(ref), i;
        Char *q = probeResult;

        for (i = 0; i < n; i++) {
            DmResType type = 0;
            DmResID resID = 0;

            DmResourceInfo(ref, i, &type, &resID, 0);
            *q++ = (Char)(type >> 24);
            *q++ = (Char)(type >> 16);
            *q++ = (Char)(type >> 8);
            *q++ = (Char)type;
            *q++ = (Char)('0' + resID % 10);
            *q++ = ' ';
        }
        *q = 0;
        probe("order", "unsaved", probeResult);
        i = DmFindResource(ref, 'psys', 7, 0);
        if (i != 0xFFFF) {
            MemHandle h = DmGetResourceIndex(ref, i);
            UInt8 *bytes = MemHandleLock(h);
            UInt16 k, size = (UInt16)MemHandleSize(h);

            q = probeResult;
            for (k = 0; k < size; k++) {
                *q++ = "0123456789ABCDEF"[bytes[k] >> 4];
                *q++ = "0123456789ABCDEF"[bytes[k] & 15];
            }
            *q = 0;
            probe("modem", "unsaved", probeResult);
            MemHandleUnlock(h);
            DmReleaseResource(h);
        }
        DmCloseDatabase(ref);
    }


    probeEnd();
    return 0;
}
