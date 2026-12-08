/*
 * PrefSetPreference changing a preference: Auto-off (prefAutoOffDuration)
 * read, the system's preferences' first eighteen bytes; set to 3, read
 * again, the bytes again; set back to 2 after. Then SysSetAutoOffTime
 * of 180 seconds, what it answers, of 120, what it answers.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void bytes(const Char *when)
{
    SystemPreferencesType prefs;

    MemSet(&prefs, sizeof(prefs), 0xAA);
    PrefGetPreferences(&prefs);
    probeHex(probeResult, (const UInt8 *)&prefs, 18);
    probe("preferences", when, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    number("auto-off", "before", (Int32)PrefGetPreference(prefAutoOffDuration));
    bytes("before");
    PrefSetPreference(prefAutoOffDuration, 3);
    number("auto-off", "after", (Int32)PrefGetPreference(prefAutoOffDuration));
    bytes("after");
    PrefSetPreference(prefAutoOffDuration, 2);
    number("auto-off", "back", (Int32)PrefGetPreference(prefAutoOffDuration));
    bytes("back");
    number("auto-off time", "180", (Int32)SysSetAutoOffTime(180));
    number("auto-off time", "120", (Int32)SysSetAutoOffTime(120));
    probeEnd();
    return 0;
}
