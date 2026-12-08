/*
 * PrefSetPreference changing a preference: Auto-off (prefAutoOffDuration)
 * read, the system's preferences' first eighteen bytes; set to 3, read
 * again, the bytes again; set back to 2 after. Then SysSetAutoOffTime
 * of 180 seconds, what it answers, of 120, what it answers. Then the day
 * weeks start on (prefWeekStartDay) likewise: set to 1, Monday, and back
 * to 0. Then the formats as the Formats panel sets them for 0:00, D/M/Y
 * and 1.000,00: the date format to 1, the long date format to 8, the
 * time format to 2, the number format to 1, each read back, the bytes
 * after them all; then each set back.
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
    number("week start", "before", (Int32)PrefGetPreference(prefWeekStartDay));
    PrefSetPreference(prefWeekStartDay, 1);
    number("week start", "after", (Int32)PrefGetPreference(prefWeekStartDay));
    bytes("monday");
    PrefSetPreference(prefWeekStartDay, 0);
    number("week start", "back", (Int32)PrefGetPreference(prefWeekStartDay));
    bytes("sunday");
    PrefSetPreference(prefDateFormat, 1);
    PrefSetPreference(prefLongDateFormat, 8);
    PrefSetPreference(prefTimeFormat, 2);
    PrefSetPreference(prefNumberFormat, 1);
    number("date format", "", (Int32)PrefGetPreference(prefDateFormat));
    number("long date format", "", (Int32)PrefGetPreference(prefLongDateFormat));
    number("time format", "", (Int32)PrefGetPreference(prefTimeFormat));
    number("number format", "", (Int32)PrefGetPreference(prefNumberFormat));
    bytes("formats");
    PrefSetPreference(prefDateFormat, 0);
    PrefSetPreference(prefLongDateFormat, 7);
    PrefSetPreference(prefTimeFormat, 1);
    PrefSetPreference(prefNumberFormat, 0);
    bytes("formats back");
    probeEnd();
    return 0;
}
