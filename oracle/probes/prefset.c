/*
 * PrefSetPreference changing a preference: Auto-off (prefAutoOffDuration)
 * read, the system's preferences' first eighteen bytes; set to 3, read
 * again, the bytes again; set back to 2 after. Then SysSetAutoOffTime
 * of 180 seconds, what it answers, of 120, what it answers. Then the day
 * weeks start on (prefWeekStartDay) likewise: set to 1, Monday, and back
 * to 0. Then the formats as the Formats panel sets them for 0:00, D/M/Y
 * and 1.000,00: the date format to 1, the long date format to 8, the
 * time format to 2, the number format to 1, each read back, the bytes
 * after them all; then each set back. Then the volumes: the system's,
 * the game's and the alarm's choices read, each set to 8 and read back,
 * set back; SndGetDefaultVolume before, after SndSetDefaultVolume of a
 * system volume of 8 alone, after one of 8 for the alarm, and after both
 * set back to 64. Then each volume set to 0, the levels (the system's,
 * the game's and the alarm's sound levels, choices 8 to 10) read, and
 * the system's preferences' bytes; each
 * set back to 64, the levels read again. Then the hard buttons'
 * applications, choices 20 to 26, each set to 'sync' and read back, the
 * system preferences' bytes after, each set back.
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

static void volumes(const Char *when)
{
    number("system volume", when, (Int32)PrefGetPreference(prefSysSoundVolume));
    number("game volume", when, (Int32)PrefGetPreference(prefGameSoundVolume));
    number("alarm volume", when, (Int32)PrefGetPreference(prefAlarmSoundVolume));
}

static void levels(const Char *when)
{
    number("system level", when, (Int32)PrefGetPreference(prefSysSoundLevelV20));
    number("game level", when, (Int32)PrefGetPreference(prefGameSoundLevelV20));
    number("alarm level", when, (Int32)PrefGetPreference(prefAlarmSoundLevelV20));
}

static void defaults(const Char *when)
{
    UInt16 alarm = 0xBEEF, system = 0xBEEF, master = 0xBEEF;

    SndGetDefaultVolume(&alarm, &system, &master);
    number("default alarm", when, alarm);
    number("default system", when, system);
    number("default master", when, master);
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
    volumes("before");
    PrefSetPreference(prefSysSoundVolume, 8);
    PrefSetPreference(prefGameSoundVolume, 8);
    PrefSetPreference(prefAlarmSoundVolume, 8);
    volumes("set");
    PrefSetPreference(prefSysSoundVolume, 64);
    PrefSetPreference(prefGameSoundVolume, 64);
    PrefSetPreference(prefAlarmSoundVolume, 64);
    volumes("back");
    defaults("before");
    {
        UInt16 eight = 8, back = 64;

        SndSetDefaultVolume(0, &eight, 0);
        defaults("system");
        SndSetDefaultVolume(&eight, 0, 0);
        defaults("alarm");
        SndSetDefaultVolume(&back, &back, 0);
        defaults("back");
    }
    levels("before");
    PrefSetPreference(prefSysSoundVolume, 0);
    PrefSetPreference(prefGameSoundVolume, 0);
    PrefSetPreference(prefAlarmSoundVolume, 0);
    levels("silent");
    bytes("silent");
    PrefSetPreference(prefSysSoundVolume, 64);
    PrefSetPreference(prefGameSoundVolume, 64);
    PrefSetPreference(prefAlarmSoundVolume, 64);
    levels("loud");
    {
        UInt16 c;
        UInt32 was[7];
        Char which[4];

        for (c = 20; c <= 26; c++) {
            was[c - 20] = PrefGetPreference((SystemPreferencesChoice)c);
            PrefSetPreference((SystemPreferencesChoice)c, 'sync');
            probeNumber(which, c);
            number("creator", which, (Int32)PrefGetPreference((SystemPreferencesChoice)c));
        }
        bytes("creators");
        for (c = 20; c <= 26; c++)
            PrefSetPreference((SystemPreferencesChoice)c, was[c - 20]);
        for (c = 20; c <= 26; c++) {
            probeNumber(which, c);
            number("creator back", which, (Int32)PrefGetPreference((SystemPreferencesChoice)c));
        }
    }
    probeEnd();
    return 0;
}
