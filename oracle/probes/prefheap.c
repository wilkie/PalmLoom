/*
 * What the preferences' calls leave in the dynamic heap: chunks of a few
 * sizes made by MemPtrNew at a program's start, and again after each of
 * PrefGetPreference, PrefGetPreferences, PrefSetAppPreferences,
 * PrefGetAppPreferences and PrefGetAppPreferencesV10, none freed: where
 * each is.
 */

#include "probe.h"

static const UInt16 sizes[] = { 12, 30, 20, 34, 8, 60, 14, 36 };
#define SIZES (sizeof sizes / sizeof *sizes)
static UInt32 places[6][SIZES];

static void make(Int16 round)
{
    UInt16 i;

    for (i = 0; i < SIZES; i++)
        places[round][i] = (UInt32) MemPtrNew(sizes[i]);
}

static void tell(const Char *args, Int16 round)
{
    Char *p = probeResult;
    UInt16 i;

    for (i = 0; i < SIZES; i++) {
        if (i)
            *p++ = ' ';
        p = probeNumber(p, places[round][i]);
    }
    *p = 0;
    probe("chunks", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    SystemPreferencesType system;
    UInt32 kept = 0x12345678;
    UInt16 size = sizeof kept;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;

    make(0);
    PrefGetPreference(prefVersion);
    make(1);
    PrefGetPreferences(&system);
    make(2);
    PrefSetAppPreferences('PrHp', 1, 1, &kept, sizeof kept, true);
    make(3);
    PrefGetAppPreferences('PrHp', 1, &kept, &size, true);
    make(4);
    PrefGetAppPreferencesV10('PrHp', 1, &kept, sizeof kept);
    make(5);

    if (!probeOpen())
        return 0;
    tell("at the start", 0);
    tell("after PrefGetPreference", 1);
    tell("after PrefGetPreferences", 2);
    tell("after PrefSetAppPreferences", 3);
    tell("after PrefGetAppPreferences", 4);
    tell("after PrefGetAppPreferencesV10", 5);
    probeEnd();
    return 0;
}
