/*
 * What the system's databases in RAM hold as a probe starts, those not of
 * type DATA but the probe's own: each one's header by DmDatabaseInfo, as
 * in ramcontents.c; then each resource's type, ID and size, and its bytes
 * where the database is the preferences', which the system makes at the
 * reset, else its CRC; or each record's attributes, unique ID after the
 * first's (each reference numbering them its own way), size and CRC, the
 * ROM's sounds.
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

static void date(const Char *function, const Char *args, UInt32 value, UInt32 now)
{
    if (value <= now && now - value < 600)
        probe(function, args, "lately");
    else
        number(function, args, (Int32)value);
}

static void block(const Char *what, const Char *args, LocalID id)
{
    Char name[48];
    MemPtr p;

    StrCopy(name, what);
    if (!id) {
        StrCat(name, " none");
        number(name, args, 0);
        return;
    }
    p = MemLocalIDToLockedPtr(id, 0);
    StrCat(name, " size");
    number(name, args, (Int32)MemPtrSize(p));
    StrCopy(name, what);
    StrCat(name, " crc");
    number(name, args, (Int32)crc32(p, (UInt16)MemPtrSize(p)));
    MemPtrUnlock(p);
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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 count, i;
    UInt32 now = TimGetSeconds();

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    count = DmNumDatabases(0);
    for (i = 0; i < count; i++) {
        LocalID id = DmGetDatabase(0, i), appInfo = 0, sortInfo = 0;
        Char name[dmDBNameLength];
        UInt16 attributes = 0, version = 0;
        UInt32 crDate = 0, modDate = 0, backup = 0, modNum = 0, type = 0, creator = 0;

        if (MemLocalIDKind(id) == memIDPtr)
            continue;
        DmDatabaseInfo(0, id, name, &attributes, &version, &crDate, &modDate, &backup,
                       &modNum, &appInfo, &sortInfo, &type, &creator);
        if (creator == 'PLpb' || type == 'DATA')
            continue;
        probe("database", "", name);
        number("attributes", name, attributes);
        number("version", name, version);
        date("created", name, crDate, now);
        date("modified", name, modDate, now);
        date("backed up", name, backup, now);
        number("modification", name, (Int32)modNum);
        four("type", name, type);
        four("creator", name, creator);
        block("app info", name, appInfo);
        block("sort info", name, sortInfo);
        contents(id, name, attributes);
    }
    probeEnd();
    return 0;
}
