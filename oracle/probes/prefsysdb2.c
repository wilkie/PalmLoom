/*
 * The preferences' databases as the rest of the system's preferences are
 * set, as prefsysdb.c lists them: at the start; after PrefSetPreference
 * of the first hard button's program, Memo Pad's; of the system's sound
 * volume, nought; after SndSetDefaultVolume of the alarm's, 16; after
 * and after SysSetAutoOffTime of three minutes. A password set, by
 * PwdSet, adds a resource to Unsaved Preferences, psys 1, of 32 bytes made
 * of it (seen by a local scout): PalmLoom does not make it, and it is not
 * recorded.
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
    UInt16 alarm = 16;


    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    listed("start");
    PrefSetPreference(prefHard1CharAppCreator, 'memo');
    listed("button");
    PrefSetPreference(prefSysSoundVolume, 0);
    listed("system volume");
    SndSetDefaultVolume(&alarm, 0, 0);
    listed("alarm volume");
    SysSetAutoOffTime(180);
    listed("auto off");
    probeEnd();
    return 0;
}
