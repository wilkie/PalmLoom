/*
 * The database directory, as the Launcher's Info dialog walks it: card
 * 0's databases in order by DmGetDatabase, those whose LocalID is a
 * pointer's, the ROM's, each with its name, attributes, type, creator and
 * version, and its records and bytes by DmDatabaseSize; how many are the
 * ROM's, and that they come first. Then the card's ROM and RAM sizes by
 * MemCardInfo, the rest asked for by nil pointers; how many cards, and
 * RAM heaps; and each heap's ID, whether it is ROM, and its size.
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
    UInt16 count, i, heaps, rom = 0, first = 0xFFFF;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    count = DmNumDatabases(0);
    for (i = 0; i < count; i++) {
        LocalID id = DmGetDatabase(0, i);
        Char name[dmDBNameLength];
        UInt16 attributes = 0, version = 0;
        UInt32 type = 0, creator = 0, records = 0, total = 0, data = 0;

        if (MemLocalIDKind(id) != memIDPtr) {
            if (first == 0xFFFF)
                first = i;
            continue;
        }
        rom++;
        name[0] = 0;
        DmDatabaseInfo(0, id, name, &attributes, &version, 0, 0, 0, 0, 0,
                       0, &type, &creator);
        DmDatabaseSize(0, id, &records, &total, &data);
        probe("name", "", name);
        number("attributes", name, attributes);
        four("type", name, type);
        four("creator", name, creator);
        number("version", name, version);
        number("records", name, (Int32)records);
        number("total bytes", name, (Int32)total);
        number("data bytes", name, (Int32)data);
    }
    number("ROM databases", "", rom);
    number("first not the ROM's", "", first);
    {
        UInt32 romSize = 0, ram = 0;
        Err err = MemCardInfo(0, 0, 0, 0, 0, &romSize, &ram, 0);

        number("MemCardInfo", "", err);
        number("card rom size", "", (Int32)romSize);
        number("card ram size", "", (Int32)ram);
    }
    number("cards", "", MemNumCards());
    number("RAM heaps", "", MemNumRAMHeaps(0));
    heaps = MemNumHeaps(0);
    number("heaps", "", heaps);
    for (i = 0; i < heaps; i++) {
        UInt16 heap = MemHeapID(0, i);
        Char which[8];

        StrIToA(which, heap);
        number("heap is ROM", which, MemHeapFlags(heap) & 1);
        number("heap size", which, (Int32)MemHeapSize(heap));
    }
    probeEnd();
    return 0;
}
