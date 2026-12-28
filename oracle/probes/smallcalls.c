/*
 * Small calls: MemHeapCheck of each heap; GetCharSortValue's table, its
 * CRC-32; InsPtInitialize, and whether the insertion point is on after;
 * and CategoryGetNext of a database's categories, their names out of
 * order, from each and from all, those with no records passed by.
 */

#include "probe.h"
#include <Category.h>

extern const UInt8 *sortValues(void) SYS_TRAP(0xA294);

static DmOpenRef db;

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

static void next(const Char *when)
{
    static const UInt16 from[] = {255, 0, 1, 2, 3, 4, 5, 6, 7, 15};
    Char args[32];
    Char *p;
    UInt16 i;

    for (i = 0; i < 10; i++) {
        StrCopy(args, when);
        p = args + StrLen(args);
        *p++ = ' ';
        probeNumber(p, from[i]);
        number("next", args, CategoryGetNext(db, from[i]));
    }
}

static void record(UInt16 category)
{
    UInt16 at = dmMaxRecordIndex, attr;

    DmNewRecord(db, &at, 4);
    DmReleaseRecord(db, at, true);
    DmRecordInfo(db, at, &attr, 0, 0);
    attr = (attr & ~dmRecAttrCategoryMask) | category;
    DmSetRecordInfo(db, at, &attr, 0);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id, info;
    MemHandle h;
    UInt8 *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    number("MemHeapCheck", "0", MemHeapCheck(0));
    number("MemHeapCheck", "1", MemHeapCheck(1));
    number("MemHeapCheck", "2", MemHeapCheck(2));

    DmCreateDatabase(0, "PLsmall", 'PLpb', 'DATA', false);
    id = DmFindDatabase(0, "PLsmall");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    h = DmNewHandle(db, 276);
    p = MemHandleLock(h);
    DmSet(p, 0, 276, 0);
    DmWrite(p, 2, "Unfiled", 8);
    MemHandleUnlock(h);
    info = MemHandleToLocalID(h);
    DmSetDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, 0, &info, 0, 0, 0);
    record(0);
    next("unnamed");
    CategorySetName(db, 1, "Pears");
    CategorySetName(db, 2, "apples");
    CategorySetName(db, 3, "Zebras");
    CategorySetName(db, 4, "Bread");
    CategorySetName(db, 6, "Milk");
    next("no records");
    record(1);
    record(3);
    record(4);
    next("three");
    record(2);
    record(6);
    next("all");
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);

    {
        UInt8 hash[4];
        UInt32 crc = crc32(sortValues(), 256);

        hash[0] = (UInt8)(crc >> 24);
        hash[1] = (UInt8)(crc >> 16);
        hash[2] = (UInt8)(crc >> 8);
        hash[3] = (UInt8)crc;
        probeHex(probeResult, hash, 4);
        probe("GetCharSortValue", "", probeResult);
    }
    InsPtSetLocation(20, 20);
    InsPtEnable(true);
    number("InsPtEnabled", "on", InsPtEnabled());
    InsPtInitialize();
    number("InsPtEnabled", "initialized", InsPtEnabled());
    probeEnd();
    return 0;
}
