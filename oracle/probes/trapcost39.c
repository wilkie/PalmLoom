/*
 * As trapcost, of what setting preferences and the clock takes:
 * PrefSetPreference of a byte, a word and a long, the same and changed,
 * and of none there is; PrefGetPreference; TimSetSeconds, which launches
 * every program there is; and the search for programs gone on with. By
 * itself, and with a program of the collection beside it.
 */

#include "probe.h"

static UInt32 before;

static void start(void)
{
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
}

static void report(const Char *name)
{
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

static void set(const Char *name, SystemPreferencesChoice choice, UInt32 one, UInt32 other)
{
    UInt16 i;

    start();
    for (i = 0; i < 50; i++) {
        PrefSetPreference(choice, one);
        PrefSetPreference(choice, other);
    }
    report(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmSearchStateType search;
    UInt16 card, i, n;
    LocalID id;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    set("PrefSetPreference a byte, the same, 100", prefTimeFormat, tfColon24h, tfColon24h);
    set("PrefSetPreference a byte, changed, 100", prefTimeFormat, tfColon, tfColon24h);
    set("PrefSetPreference a word, 100", prefAutoOffDuration, 2, 3);
    set("PrefSetPreference a long, 100", prefHard1CharAppCreator, 'Prob', 'addr');
    set("PrefSetPreference of none, 100", (SystemPreferencesChoice)200, 1, 2);
    start();
    for (i = 0; i < 100; i++)
        PrefGetPreference(prefTimeFormat);
    report("PrefGetPreference, 100");
    start();
    for (i = 0; i < 5; i++)
        TimSetSeconds(TimGetSeconds() + 100);
    report("TimSetSeconds, 5");
    for (n = 0, err = DmGetNextDatabaseByTypeCreator(true, &search, 'appl', 0, false, &card, &id);
         !err; err = DmGetNextDatabaseByTypeCreator(false, &search, 'appl', 0, false, &card, &id))
        n++;
    probeNumber(probeResult, n);
    probe("programs", "", probeResult);
    start();
    for (i = 0; i < 45; i++)
        DmGetNextDatabaseByTypeCreator(true, &search, 'appl', 0, false, &card, &id);
    report("DmGetNextDatabaseByTypeCreator, the first, 45");
    start();
    for (i = 0; i < 20; i++)
        for (err = DmGetNextDatabaseByTypeCreator(true, &search, 'appl', 0, false, &card, &id);
             !err; err = DmGetNextDatabaseByTypeCreator(false, &search, 'appl', 0, false, &card, &id))
            ;
    report("DmGetNextDatabaseByTypeCreator, all, 20");
    probeEnd();
    return 0;
}
