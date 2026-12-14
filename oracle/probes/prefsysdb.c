/*
 * The preferences' databases as the system's preferences are set: each,
 * Unsaved Preferences and Saved Preferences, its modification number and
 * each resource's type, ID, size and bytes, as ramsystem.c lists them;
 * at the start; after PrefSetPreference of the time format, 24 hours;
 * after PrefSetPreference of weeks begun on Monday; and after
 * PrefSetPreferences of the preferences got with private records hidden.
 */

#include "probe.h"

static UInt32 crc32(const UInt8 *bytes, UInt16 length)
{
    UInt32 crc = 0xFFFFFFFFUL;
    UInt16 i;
    Int16 bit;

    for (i = 0; i < length; i++) {
        crc ^= bytes[i];
        for (bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ (0xEDB88320UL & (0 - (crc & 1)));
    }
    return ~crc;
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void four(const Char *function, const Char *args, UInt32 value)
{
    Char text[5];

    text[0] = (Char)(value >> 24);
    text[1] = (Char)(value >> 16);
    text[2] = (Char)(value >> 8);
    text[3] = (Char)value;
    text[4] = 0;
    probe(function, args, text);
}

static void contents(LocalID id, const Char *db, UInt16 attributes)
{
    DmOpenRef ref = DmOpenDatabase(0, id, dmModeReadOnly);
    UInt16 i, n;
    Char args[48], *p;

    if (!ref) {
        number("opened", db, 0);
        return;
    }
    if (attributes & dmHdrAttrResDB) {
        n = DmNumResources(ref);
        number("resources", db, n);
        for (i = 0; i < n; i++) {
            DmResType type;
            DmResID resID;
            MemHandle h;

            StrCopy(args, db);
            StrCat(args, " ");
            p = args + StrLen(args);
            probeNumber(p, i);
            DmResourceInfo(ref, i, &type, &resID, 0);
            four("resource type", args, type);
            number("resource id", args, resID);
            h = DmGetResourceIndex(ref, i);
            if (h) {
                UInt8 *bytes = MemHandleLock(h);
                number("size", args, (Int32)MemHandleSize(h));
                if (StrNCompare(db, "Unsaved", 7) == 0 || StrNCompare(db, "Saved", 5) == 0) {
                    UInt16 k, size = (UInt16)MemHandleSize(h);
                    Char *q = probeResult;

                    for (k = 0; k < size && k < 120; k++) {
                        *q++ = "0123456789ABCDEF"[bytes[k] >> 4];
                        *q++ = "0123456789ABCDEF"[bytes[k] & 15];
                    }
                    *q = 0;
                    probe("bytes", args, probeResult);
                } else
                    number("crc", args, (Int32)crc32(bytes, (UInt16)MemHandleSize(h)));
                MemHandleUnlock(h);
                DmReleaseResource(h);
            }
        }
    } else {
        n = DmNumRecords(ref);
        number("records", db, n);
        for (i = 0; i < n; i++) {
            UInt16 attr = 0;
            UInt32 unique = 0, first = 0;
            MemHandle h;

            StrCopy(args, db);
            StrCat(args, " ");
            p = args + StrLen(args);
            probeNumber(p, i);
            DmRecordInfo(ref, 0, 0, &first, 0);
            DmRecordInfo(ref, i, &attr, &unique, 0);
            number("attr", args, attr);
            number("unique after the first's", args, (Int32)(unique - first));
            h = DmQueryRecord(ref, i);
            if (h) {
                UInt8 *bytes = MemHandleLock(h);
                number("size", args, (Int32)MemHandleSize(h));
                number("crc", args, (Int32)crc32(bytes, (UInt16)MemHandleSize(h)));
                MemHandleUnlock(h);
            }
        }
    }
    DmCloseDatabase(ref);
}

static void listed(const Char *when)
{
    const Char *names[2] = { "Unsaved Preferences", "Saved Preferences" };
    UInt16 k, attributes;
    UInt32 modifications;
    LocalID id;
    Char args[48];

    probeNote(when);
    for (k = 0; k < 2; k++) {
        id = DmFindDatabase(0, names[k]);
        if (!id)
            continue;
        attributes = 0;
        modifications = 0;
        DmDatabaseInfo(0, id, 0, &attributes, 0, 0, 0, 0, &modifications, 0, 0, 0, 0);
        StrCopy(args, names[k]);
        StrCat(args, " ");
        StrCat(args, when);
        number("modifications", args, (Int32)modifications);
        contents(id, names[k], attributes);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    SystemPreferencesType prefs;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    listed("start");
    PrefSetPreference(prefTimeFormat, tfColon24h);
    listed("time format");
    PrefSetPreference(prefWeekStartDay, 1);
    listed("week start");
    PrefGetPreferences(&prefs);
    prefs.hideSecretRecords = true;
    PrefSetPreferences(&prefs);
    listed("hidden");
    probeEnd();
    return 0;
}
