/*
 * DmCreateDatabaseFromImage of images built here in a chunk: one of
 * records, their attributes, unique IDs, an empty one among them, its
 * application information, dates, version, modification number and ID
 * seed; the same again, its name taken; one read-only with no record; one
 * with no record but its application information, ended where a first
 * record would begin; one of resources; one whose name is too long.
 * What is made of each is told, and a record made in the first after.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void hex(const Char *function, const Char *args, MemHandle h)
{
    UInt8 *bytes;

    if (!h) {
        probe(function, args, "none");
        return;
    }
    bytes = MemHandleLock(h);
    probeHex(probeResult, bytes, (UInt16)MemHandleSize(h));
    probe(function, args, probeResult);
    MemHandleUnlock(h);
}

static void put16(UInt8 *to, UInt16 value)
{
    to[0] = value >> 8;
    to[1] = (UInt8)value;
}

static void put32(UInt8 *to, UInt32 value)
{
    put16(to, value >> 16);
    put16(to + 2, (UInt16)value);
}

/* The header: 78 bytes, its application information where asked. */
static void header(UInt8 *image, const Char *name, UInt16 attributes, UInt32 info, UInt16 count, UInt32 seed)
{
    MemSet(image, 300, 0);
    StrCopy((Char *)image, name);
    put16(image + 32, attributes);
    put16(image + 34, 7);
    put32(image + 36, 0xA0000001UL);
    put32(image + 40, 0xA0000002UL);
    put32(image + 44, 0xA0000003UL);
    put32(image + 48, 41);
    put32(image + 52, info);
    put32(image + 60, 'Kind');
    put32(image + 64, 'pLm1');
    put32(image + 68, seed);
    put16(image + 76, count);
}

static UInt8 *entry(UInt8 *at, UInt32 offset, UInt8 attributes, UInt32 unique)
{
    put32(at, offset);
    put32(at + 4, unique);
    at[4] = attributes;
    return at + 8;
}

static void made(const Char *name)
{
    LocalID id = DmFindDatabase(0, name), info = 0;
    UInt16 attributes = 0, version = 0, count, i, attr;
    UInt32 created = 0, modified = 0, backed = 0, number1 = 0, kind = 0, creator = 0, unique, records = 0;
    DmOpenRef db;
    MemHandle h;
    Char args[40];

    number("found", name, id != 0);
    if (!id)
        return;
    DmDatabaseInfo(0, id, 0, &attributes, &version, &created, &modified, &backed, &number1, &info, 0, &kind, &creator);
    number("attributes", name, attributes);
    number("version", name, version);
    number("created", name, created);
    number("modified, the image's", name, modified == 0xA0000002UL);
    number("modified, now", name, TimGetSeconds() - modified < 5);
    number("backed up", name, backed);
    number("modification", name, number1);
    number("kind", name, kind);
    number("creator", name, creator);
    DmDatabaseSize(0, id, &records, 0, 0);
    number("size's records", name, records);
    db = DmOpenDatabase(0, id, attributes & dmHdrAttrReadOnly ? dmModeReadOnly : dmModeReadWrite);
    if (info)
        hex("application information", name, (MemHandle)MemLocalIDToGlobal(info, 0));
    else
        probe("application information", name, "none");
    count = DmNumRecords(db);
    number("entries", name, count);
    for (i = 0; i < count; i++) {
        StrCopy(args, name);
        StrCat(args, " ");
        probeNumber(args + StrLen(args), i);
        if (attributes & dmHdrAttrResDB) {
            DmResType type = 0;
            UInt16 resource = 0;

            DmResourceInfo(db, i, &type, &resource, 0);
            number("type", args, type);
            number("id", args, resource);
            h = DmGetResourceIndex(db, i);
            hex("bytes", args, h);
            DmReleaseResource(h);
        } else {
            attr = 0;
            unique = 0;
            DmRecordInfo(db, i, &attr, &unique, 0);
            number("record attributes", args, attr);
            number("unique", args, unique);
            hex("bytes", args, DmQueryRecord(db, i));
        }
    }
    if (!(attributes & (dmHdrAttrResDB | dmHdrAttrReadOnly))) {
        i = dmMaxRecordIndex;
        h = DmNewRecord(db, &i, 4);
        DmReleaseRecord(db, i, true);
        DmRecordInfo(db, i, 0, &unique, 0);
        number("new's index", name, i);
        /* The low twelve bits: the rest is the system's (case:datamgr). */
        number("new's unique", name, unique & 0xFFF);
        DmRemoveRecord(db, i);
    }
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt8 *image, *at;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    image = MemPtrNew(150);
    MemPtrFree(image);
    image = MemPtrNew(300);
    for (i = 0; i < 300; i++)
        image[i] = 0;

    /* Four records from 118: the application information's ten first, then
     * 6 bytes, none, 3 and the rest. */
    header(image, "Image One", dmHdrAttrBackup | 0x8000, 118, 4, 0x123456UL);
    at = entry(image + 78, 128, 0x41, 0x000101UL);
    at = entry(at, 134, 0x02, 0x000102UL);
    at = entry(at, 134, 0xA3, 0x000103UL);
    at = entry(at, 137, 0x14, 0x000000UL);
    for (i = 118; i < 300; i++)
        image[i] = i;
    MemPtrResize(image, 150);
    number("DmCreateDatabaseFromImage", "records", DmCreateDatabaseFromImage(image));
    number("DmGetLastErr", "records", DmGetLastErr());
    made("Image One");
    number("DmCreateDatabaseFromImage", "again", DmCreateDatabaseFromImage(image));
    number("DmGetLastErr", "again", DmGetLastErr());
    MemPtrFree(image);

    /* No ID seed, and each record's ID nought. */
    image = MemPtrNew(300);
    header(image, "Image Two", 0, 0, 2, 0);
    at = entry(image + 78, 100, 0, 0);
    at = entry(at, 104, 0x80, 0);
    MemPtrResize(image, 110);
    number("DmCreateDatabaseFromImage", "no seed", DmCreateDatabaseFromImage(image));
    made("Image Two");
    MemPtrFree(image);

    image = MemPtrNew(300);
    header(image, "Image Three", dmHdrAttrReadOnly | dmHdrAttrAppInfoDirty, 0, 0, 5);
    MemPtrResize(image, 80);
    number("DmCreateDatabaseFromImage", "none", DmCreateDatabaseFromImage(image));
    made("Image Three");
    MemPtrFree(image);

    image = MemPtrNew(300);
    header(image, "Image Five", dmHdrAttrAppInfoDirty, 90, 0, 5);
    put32(image + 78, 96);
    for (i = 90; i < 300; i++)
        image[i] = i;
    MemPtrResize(image, 110);
    number("DmCreateDatabaseFromImage", "information", DmCreateDatabaseFromImage(image));
    made("Image Five");
    MemPtrFree(image);

    image = MemPtrNew(300);
    header(image, "Image Four", dmHdrAttrResDB, 0, 2, 9);
    put32(image + 78, 'tSTR');
    put16(image + 82, 1001);
    put32(image + 84, 100);
    put32(image + 88, 'data');
    put16(image + 92, 3);
    put32(image + 94, 103);
    for (i = 100; i < 300; i++)
        image[i] = i;
    MemPtrResize(image, 110);
    number("DmCreateDatabaseFromImage", "resources", DmCreateDatabaseFromImage(image));
    made("Image Four");
    MemPtrFree(image);

    image = MemPtrNew(300);
    header(image, "An image of a name far too long", 0, 0, 0, 0);
    image[31] = 'x';
    image[32] = 'y';
    image[33] = 0;
    MemPtrResize(image, 80);
    number("DmCreateDatabaseFromImage", "long name", DmCreateDatabaseFromImage(image));
    MemPtrFree(image);
    probeEnd();
    return 0;
}
