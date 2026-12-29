/*
 * PrefSetPreferences changing what it is given: the eighteen bytes and
 * the choices PrefGetPreference answers of them, 1 to 13, with the three
 * volumes, before; after Auto-off, byte 8, is set to 3, and what
 * SysSetAutoOffTime of 120 seconds then answers; after the date, long
 * date, week's start, time and number formats, bytes 3 to 7, are set to
 * 1, 8, 1, 2 and 1; after the three sound levels, bytes 9 to 11, are set
 * to 1, off; after the country, byte 2, is set to 5; and after all are
 * set back.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void say(const Char *when)
{
    SystemPreferencesType prefs;
    Char which[4];
    UInt16 c;

    MemSet(&prefs, sizeof(prefs), 0xAA);
    PrefGetPreferences(&prefs);
    probeHex(probeResult, (const UInt8 *)&prefs, 18);
    probe("preferences", when, probeResult);
    for (c = 1; c <= 13; c++) {
        probeNumber(which, c);
        StrCopy(probeArgs, when);
        StrCat(probeArgs, " ");
        StrCat(probeArgs, which);
        number("choice", probeArgs, (Int32)PrefGetPreference((SystemPreferencesChoice)c));
    }
    number("system volume", when, (Int32)PrefGetPreference(prefSysSoundVolume));
    number("game volume", when, (Int32)PrefGetPreference(prefGameSoundVolume));
    number("alarm volume", when, (Int32)PrefGetPreference(prefAlarmSoundVolume));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    /* Room for a later structure than the eighteen bytes. */
    UInt8 was[128], now[128];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    say("before");
    MemSet(was, sizeof(was), 0);
    PrefGetPreferences((SystemPreferencesPtr)was);
    MemMove(now, was, sizeof(was));
    now[8] = 3;
    PrefSetPreferences((SystemPreferencesPtr)now);
    say("auto-off");
    number("auto-off time", "120", (Int32)SysSetAutoOffTime(120));
    now[3] = 1;
    now[4] = 8;
    now[5] = 1;
    now[6] = 2;
    now[7] = 1;
    PrefSetPreferences((SystemPreferencesPtr)now);
    say("formats");
    now[9] = 1;
    now[10] = 1;
    now[11] = 1;
    PrefSetPreferences((SystemPreferencesPtr)now);
    say("levels");
    now[2] = 5;
    PrefSetPreferences((SystemPreferencesPtr)now);
    say("country");
    PrefSetPreferences((SystemPreferencesPtr)was);
    say("back");
    probeEnd();
    return 0;
}
