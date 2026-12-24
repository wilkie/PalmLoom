/*
 * As trapcost, of what programs call as they first set up their
 * databases (DietLog's launch, traced): DmFindDatabase of a name no
 * database has, of the database made last and of the first made, with
 * none, ten and twenty databases of the probe's own made;
 * PrefGetAppPreferences that finds none, saved and not;
 * PrefGetPreferences; CategoryInitialize of a record's app info from the
 * probe's own categories. Each 50 times, and 50 of TimGetTicks for the
 * loop's own measure. The databases are deleted after.
 */

#include "probe.h"

#define TIMES 50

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

static void named(Char *out, Int16 n)
{
    StrCopy(out, "PLtc21 ");
    StrIToA(out + StrLen(out), n);
}

static void finds(const Char *what, const Char *name)
{
    Int16 i;
    volatile LocalID sink = 0;
    Char label[40];
    start();
    for (i = 0; i < TIMES; i++)
        sink += DmFindDatabase(0, name);
    StrCopy(label, what);
    report(label);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 i, made = 0;
    Char name[32], first[32], label[48];
    UInt8 buffer[64];
    UInt16 size;
    SystemPreferencesType prefs;
    LocalID id;
    DmOpenRef ref;
    MemHandle record;
    UInt16 at = 0;
    volatile UInt32 sink = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    start();
    for (i = 0; i < TIMES; i++)
        sink += TimGetTicks();
    report("TimGetTicks, 50");

    named(first, 0);
    for (; made <= 20; made++) {
        if (made == 0 || made == 10 || made == 20) {
            StrCopy(label, "DmFindDatabase of none, made ");
            StrIToA(label + StrLen(label), made);
            finds(label, "PLtc21 none");
            if (made > 0) {
                named(name, made - 1);
                StrCopy(label, "DmFindDatabase of the last, made ");
                StrIToA(label + StrLen(label), made);
                finds(label, name);
                StrCopy(label, "DmFindDatabase of the first, made ");
                StrIToA(label + StrLen(label), made);
                finds(label, first);
            }
        }
        if (made < 20) {
            named(name, made);
            DmCreateDatabase(0, name, 'PLtc', 'DATA', false);
        }
    }

    start();
    for (i = 0; i < TIMES; i++) {
        size = sizeof(buffer);
        sink += PrefGetAppPreferences('PLnf', 0, buffer, &size, true);
    }
    report("PrefGetAppPreferences of none, saved, 50");
    start();
    for (i = 0; i < TIMES; i++) {
        size = sizeof(buffer);
        sink += PrefGetAppPreferences('PLnf', 0, buffer, &size, false);
    }
    report("PrefGetAppPreferences of none, unsaved, 50");
    start();
    for (i = 0; i < TIMES; i++)
        PrefGetPreferences(&prefs);
    report("PrefGetPreferences, 50");

    id = DmFindDatabase(0, first);
    ref = DmOpenDatabase(0, id, dmModeReadWrite);
    record = DmNewRecord(ref, &at, sizeof(AppInfoType));
    start();
    for (i = 0; i < TIMES; i++) {
        CategoryInitialize((AppInfoPtr)MemHandleLock(record), 1000);
        MemHandleUnlock(record);
    }
    report("CategoryInitialize, 50");
    DmReleaseRecord(ref, at, true);
    DmCloseDatabase(ref);

    for (i = 0; i < 20; i++) {
        named(name, i);
        DmDeleteDatabase(0, DmFindDatabase(0, name));
    }
    probeEnd();
    return 0;
}
