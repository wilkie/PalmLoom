/*
 * SndCreateMidiList: the System's MIDI sounds, which the Date Book lists
 * for its alarm. The System MIDI Sounds database, made in RAM when the
 * device starts, its type, creator and records; then the list of creator
 * psys, of one database and of many, of any creator, and of one with
 * none. A name and a record's MIDI data are the ROM's: recorded by their
 * lengths and CRC-32s, as pictures are, and never themselves. A unique ID
 * is recorded in its low twelve bits: the rest is the system's, and
 * differs between the retail and the debug ROM (case:datamgr).
 */

#include "probe.h"

/* CRC-32, as picture.h has it. */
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

static void named(const Char *function, const Char *args, const Char *name)
{
    UInt16 length = StrLen(name);
    Char *p = probeNumber(probeResult, length);

    *p++ = ' ';
    probeNumber(p, (Int32)crc32((const UInt8 *)name, length));
    probe(function, args, probeResult);
}

static void records(LocalID id)
{
    DmOpenRef db = DmOpenDatabase(0, id, dmModeReadOnly);
    UInt16 i, n, attr;
    UInt32 unique;
    MemHandle h;
    UInt8 *bytes;
    Char args[16];

    number("opened", "", db != 0);
    if (!db)
        return;
    n = DmNumRecords(db);
    number("records", "", n);
    for (i = 0; i < n; i++) {
        StrCopy(args, "record ");
        probeNumber(args + 7, i);
        DmRecordInfo(db, i, &attr, &unique, 0);
        number("attr", args, attr);
        number("unique", args, (Int32)(unique & 0xFFF));
        h = DmQueryRecord(db, i);
        if (!h)
            continue;
        number("size", args, (Int32)MemHandleSize(h));
        bytes = MemHandleLock(h);
        number("signature", args, (Int32)*(UInt32 *)bytes);
        number("offset", args, bytes[4]);
        number("reserved", args, bytes[5]);
        named("name", args, (const Char *)bytes + 6);
        {
            UInt32 size = MemHandleSize(h);
            Char *p = probeNumber(probeResult, (Int32)(size - bytes[4]));

            *p++ = ' ';
            probeNumber(p, (Int32)crc32(bytes + bytes[4], (UInt16)(size - bytes[4])));
            probe("data", args, probeResult);
        }
        MemHandleUnlock(h);
    }
    DmCloseDatabase(db);
}

static void list(const Char *which, UInt32 creator, Boolean multiple, LocalID found)
{
    UInt16 count = 0xBEEF, i;
    MemHandle h = 0;
    SndMidiListItemType *items;
    Boolean ok;
    Char args[24];

    probeNote(which);
    ok = SndCreateMidiList(creator, multiple, &count, &h);
    number("answer", which, ok);
    number("count", which, count);
    number("handle", which, h != 0);
    if (!h)
        return;
    number("size", which, (Int32)MemHandleSize(h));
    items = MemHandleLock(h);
    for (i = 0; i < count; i++) {
        StrCopy(args, "item ");
        probeNumber(args + 5, i);
        named("name", args, items[i].name);
        number("unique", args, (Int32)(items[i].uniqueRecID & 0xFFF));
        number("found database", args, items[i].dbID == found);
        number("card", args, items[i].cardNo);
    }
    MemHandleUnlock(h);
    MemHandleFree(h);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id;
    UInt32 type = 0, creator = 0;
    UInt16 attributes = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("database");
    id = DmFindDatabase(0, "System MIDI Sounds");
    number("found", "", id != 0);
    if (id) {
        DmDatabaseInfo(0, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, &type, &creator);
        number("type", "", (Int32)type);
        number("creator", "", (Int32)creator);
        number("attributes", "", attributes);
        records(id);
    }
    list("psys", 'psys', false, id);
    list("psys many", 'psys', true, id);
    list("any", 0, true, id);
    list("none", 'none', false, id);
    probeEnd();
    return 0;
}
