/*
 * The preferences' calls the corpus's Database makes, each followed by
 * the Unsaved and Saved Preferences' counts, for a program installed a
 * resource at a time: PrefGetAppPreferencesV10 of a creator with none,
 * PrefSetAppPreferencesV10 of it, the same of another creator, the first
 * set again, DlkGetSyncInfo, PrefGetPreferences, and FrmGotoForm with
 * the events after it for a second.
 */

#include "probe.h"

Err SyncInfo(UInt32 *succ, UInt32 *last, void *state, Char *name, Char *log, Int32 *len) SYS_TRAP(0xA2A9);

static void counts(const Char *after)
{
    UInt32 unsaved, saved;

    DmDatabaseSize(0, DmFindDatabase(0, "Unsaved Preferences"), &unsaved, 0, 0);
    DmDatabaseSize(0, DmFindDatabase(0, "Saved Preferences"), &saved, 0, 0);
    StrPrintF(probeResult, "%ld %ld", unsaved, saved);
    probe("counts", after, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt8 bytes[24];
    UInt16 size = sizeof bytes;
    SystemPreferencesType prefs;
    Char user[42];
    EventType event;
    UInt32 until;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    MemSet(bytes, sizeof bytes, 7);
    counts("first");
    PrefGetAppPreferencesV10('prbA', 1, bytes, size);
    counts("get of none");
    PrefSetAppPreferencesV10('prbA', 1, bytes, sizeof bytes);
    counts("set");
    PrefGetAppPreferencesV10('prbB', 1, bytes, size);
    PrefSetAppPreferencesV10('prbB', 1, bytes, 8);
    counts("another set");
    PrefSetAppPreferencesV10('prbA', 1, bytes, sizeof bytes);
    counts("set again");
    SyncInfo(0, 0, 0, user, 0, 0);
    counts("DlkGetSyncInfo");
    PrefGetPreferences(&prefs);
    counts("PrefGetPreferences");
    FrmGotoForm(1000);
    until = TimGetTicks() + 100;
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 10);
        if (event.eType == frmLoadEvent) {
            FormPtr form = FrmInitForm(1000);
            FrmSetActiveForm(form);
        } else if (event.eType == frmOpenEvent) {
            FrmDrawForm(FrmGetActiveForm());
        }
    }
    counts("a form");
    probeEnd();
    return 0;
}
