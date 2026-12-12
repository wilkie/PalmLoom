/*
 * The databases in RAM as a probe starts, as the Launcher's Info dialog
 * walks them: card 0's databases by DmGetDatabase after the ROM's, each
 * with its name, attributes, type, creator and version, and its records
 * and bytes by DmDatabaseSize; then the storage heap's free bytes and
 * its largest free chunk, by MemHeapFreeBytes.
 */

#include "probe.h"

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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 count, i, n = 0;
    UInt32 free = 0, largest = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    count = DmNumDatabases(0);
    for (i = 0; i < count; i++) {
        LocalID id = DmGetDatabase(0, i);
        Char name[dmDBNameLength], which[8];
        UInt16 attributes = 0, version = 0;
        UInt32 type = 0, creator = 0, records = 0, total = 0, data = 0;

        if (MemLocalIDKind(id) == memIDPtr)
            continue;
        DmDatabaseInfo(0, id, name, &attributes, &version, 0, 0, 0, 0, 0, 0, &type, &creator);
        DmDatabaseSize(0, id, &records, &total, &data);
        StrCopy(which, "ram ");
        probeNumber(which + 4, n++);
        probe("name", which, name);
        number("attributes", which, attributes);
        number("version", which, version);
        four("type", which, type);
        four("creator", which, creator);
        number("records", which, (Int32)records);
        number("total bytes", which, (Int32)total);
        number("data bytes", which, (Int32)data);
    }
    number("RAM databases", "", n);
    MemHeapFreeBytes(MemHeapID(0, 1), &free, &largest);
    number("storage free", "", (Int32)free);
    number("storage largest", "", (Int32)largest);
    probeEnd();
    return 0;
}
