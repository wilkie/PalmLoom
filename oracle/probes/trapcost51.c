/*
 * What a program's preferences take where they are kept and where they are
 * not, and the search for databases gone on with among memory's, among the
 * ROM's and from the one to the other, timed, with a program installed beside.
 */

#include "probe.h"

static UInt32 before;

static void start(void)
{
    UInt32 now = TimGetTicks();

    while ((before = TimGetTicks()) == now)
        ;
}

static void report(const Char *name)
{
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

static void gone(const Char *name, UInt32 type)
{
    DmSearchStateType search;
    UInt16 card, i, n = 0;
    LocalID id;
    Err err;

    start();
    for (i = 0; i < 40; i++)
        for (n = 0, err = DmGetNextDatabaseByTypeCreator(true, &search, type, 0, false, &card, &id);
             !err; err = DmGetNextDatabaseByTypeCreator(false, &search, type, 0, false, &card, &id))
            n++;
    report(name);
    probeNumber(probeResult, n);
    probe("found", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt8 bytes[8];
    UInt16 i, size;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    MemSet(bytes, sizeof(bytes), 7);
    start();
    for (i = 0; i < 100; i++) {
        size = sizeof(bytes);
        PrefGetAppPreferences('Pro1', 1, bytes, &size, true);
    }
    report("PrefGetAppPreferences of none, 100");
    PrefSetAppPreferences('Pro1', 1, 1, bytes, sizeof(bytes), true);
    start();
    for (i = 0; i < 100; i++) {
        size = sizeof(bytes);
        PrefGetAppPreferences('Pro1', 1, bytes, &size, true);
    }
    report("PrefGetAppPreferences, 100");
    start();
    for (i = 0; i < 100; i++)
        PrefSetAppPreferences('Pro1', 1, 1, bytes, sizeof(bytes), true);
    report("PrefSetAppPreferences again, 100");
    start();
    for (i = 0; i < 20; i++)
        PrefSetAppPreferences('Pro1', 10 + i, 1, bytes, sizeof(bytes), true);
    report("PrefSetAppPreferences the first time, 20");
    start();
    for (i = 0; i < 100; i++)
        PrefGetAppPreferencesV10('Pro2', 1, bytes, sizeof(bytes));
    report("PrefGetAppPreferencesV10 of none, 100");
    PrefSetAppPreferencesV10('Pro2', 1, bytes, sizeof(bytes));
    start();
    for (i = 0; i < 100; i++)
        PrefGetAppPreferencesV10('Pro2', 1, bytes, sizeof(bytes));
    report("PrefGetAppPreferencesV10, 100");
    start();
    for (i = 0; i < 100; i++)
        PrefSetAppPreferencesV10('Pro2', 1, bytes, sizeof(bytes));
    report("PrefSetAppPreferencesV10 again, 100");
    gone("programs, 40", 'appl');
    gone("panels, 40", 'panl');
    gone("data, 40", 'DATA');
    probeEnd();
    return 0;
}
