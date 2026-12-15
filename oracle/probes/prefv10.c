/*
 * PrefGetAppPreferencesV10 and PrefSetAppPreferencesV10, the calls of
 * Palm OS 1.0 a program's preferences were kept by: what is answered
 * before any are set; set, read back at their version, an older and a
 * newer, into a buffer larger and smaller; then what the later calls and
 * the preferences' databases see of them, and the V10 calls of
 * preferences set by the later ones.
 */

#include "probe.h"

static void got(const Char *name, UInt32 type, Int16 version, UInt16 size)
{
    UInt8 buffer[12];
    Char text[60], *end;
    Boolean found;

    MemSet(buffer, sizeof buffer, 0xAA);
    found = PrefGetAppPreferencesV10(type, version, buffer, size);
    end = probeNumber(text, found);
    *end++ = ' ';
    probeHex(end, buffer, sizeof buffer);
    probe("V10", name, text);
}

static void later(const Char *name, UInt32 creator, UInt16 id, Boolean saved)
{
    UInt8 buffer[12];
    UInt16 size = sizeof buffer;
    Int16 version;
    Char text[60], *end;

    MemSet(buffer, sizeof buffer, 0xAA);
    version = PrefGetAppPreferences(creator, id, buffer, &size, saved);
    end = probeNumber(text, version);
    *end++ = ' ';
    end = probeNumber(end, size);
    *end++ = ' ';
    probeHex(end, buffer, sizeof buffer);
    probe("later", name, text);
}

/* The resources of type `type` in a preferences database, by ID and bytes. */
static void listed(const Char *database, UInt32 type)
{
    DmOpenRef db = DmOpenDatabase(0, DmFindDatabase(0, database), dmModeReadOnly);
    UInt16 i, count, id;
    UInt32 kind;
    MemHandle h;
    Char text[200], *end = text;

    count = DmNumResources(db);
    *end = 0;
    for (i = 0; i < count; i++) {
        DmResourceInfo(db, i, &kind, &id, 0);
        if (kind != type)
            continue;
        h = DmGetResourceIndex(db, i);
        end = probeNumber(end, id);
        *end++ = ':';
        end = probeHex(end, MemHandleLock(h), MemHandleSize(h));
        MemHandleUnlock(h);
        DmReleaseResource(h);
        *end++ = ' ';
        *end = 0;
    }
    DmCloseDatabase(db);
    probe("listed", database, text);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static UInt8 six[] = {'a', 'b', 'c', 'd', 'e', 'f'};
    static UInt8 five[] = {'v', 'w', 'x', 'y', 'z'};

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    got("none set", 'PLpv', 3, 8);
    PrefSetAppPreferencesV10('PLpv', 3, six, sizeof six);
    got("version 3, 8 bytes", 'PLpv', 3, 8);
    got("version 2", 'PLpv', 2, 8);
    got("version 4", 'PLpv', 4, 8);
    got("version 3, 4 bytes", 'PLpv', 3, 4);
    later("id 0, saved", 'PLpv', 0, true);
    later("id 0, unsaved", 'PLpv', 0, false);
    listed("Saved Preferences", 'PLpv');
    listed("Unsaved Preferences", 'PLpv');
    PrefSetAppPreferences('PLpw', 0, 5, five, sizeof five, true);
    got("set later, saved, version 5", 'PLpw', 5, 8);
    PrefSetAppPreferences('PLpx', 0, 5, five, sizeof five, false);
    got("set later, unsaved, version 5", 'PLpx', 5, 8);
    PrefSetAppPreferencesV10('PLpv', 7, five, sizeof five);
    got("set again, version 7", 'PLpv', 7, 8);
    listed("Saved Preferences", 'PLpv');
    probeEnd();
    return 0;
}
