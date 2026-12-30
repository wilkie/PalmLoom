/*
 * The system preferences' version changed, by PrefSetPreference and by
 * PrefSetPreferences: the block made anew by the steps from each version
 * to 4, its 76 bytes after, and the features the first step sets. Then a
 * library removed twice, and one of the reference -1.
 */

#include "alerts.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void hex(const Char *function, const Char *args, const UInt8 *bytes, UInt16 count)
{
    probeHex(probeResult, bytes, count);
    probe(function, args, probeResult);
}

static void block(const Char *args)
{
    MemHandle h;
    UInt8 *bytes;
    UInt32 value;

    number("PrefGetPreference", args, PrefGetPreference(prefVersion));
    h = DmGet1Resource('psys', 0);
    if (!h) {
        DmOpenRef db = PrefOpenPreferenceDB(true);

        h = DmGet1Resource('psys', 0);
        bytes = MemHandleLock(h);
        hex("block", args, bytes, 38);
        hex("block's rest", args, bytes + 38, 38);
        MemHandleUnlock(h);
        DmReleaseResource(h);
        DmCloseDatabase(db);
    }
    value = 0xBEEF;
    number("FtrGet", "psys 5", FtrGet('psys', 5, &value));
    number("the country", args, value);
    value = 0xBEEF;
    number("FtrGet", "psys 6", FtrGet('psys', 6, &value));
    number("the language", args, value);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 versions[] = {5, 3, 2, 1, 0, 0xFFFF};
    static UInt8 mine[18];
    UInt16 i, ref = 0xBEEF;
    Char args[24];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    alertsOpen();
    block("before");
    for (i = 0; i < sizeof versions / 2; i++) {
        /* Something of each step's to see set or left. */
        PrefSetPreference(prefDateFormat, 3);
        PrefSetPreference(prefTimeFormat, 5);
        PrefSetPreference(prefWeekStartDay, 1);
        PrefSetPreference(prefAutoOffDuration, 3);
        PrefSetPreference(prefVersion, versions[i]);
        StrCopy(args, "version ");
        probeNumber(args + 8, versions[i]);
        block(args);
    }
    PrefGetPreferences((SystemPreferencesPtr)mine);
    mine[1] = 1;
    mine[3] = 7;
    mine[8] = 1;
    PrefSetPreferences((SystemPreferencesPtr)mine);
    block("all, version 1");
    mine[1] = 3;
    mine[3] = 7;
    mine[8] = 1;
    PrefSetPreferences((SystemPreferencesPtr)mine);
    block("all, version 3");

    number("SysLibLoad", "", SysLibLoad('htal', 'hpad', &ref));
    ALERTS("SysLibRemove", "once", SysLibRemove(ref));
    ALERTS("SysLibRemove", "twice", SysLibRemove(ref));
    ALERTS("SysLibRemove", "-1", SysLibRemove(0xFFFF));
    alertsClose();
    probeEnd();
    return 0;
}
