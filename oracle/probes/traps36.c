/*
 * Traps programs of the day call that nothing else here asks:
 *
 * * Crc16CalcBlock of bytes, of nought bytes, and seeded, as ToDo PLUS
 *   checks its records.
 * * DmDeleteCategory of a database of six records, two in category 1:
 *   its answer, and each record's attributes and whether it has data
 *   after, as icq empties a category.
 * * PrefOpenPreferenceDBV10, as OnTap opens it: whether a database is
 *   open, its name, and that it closes.
 * * LstEraseList of a list drawn, pictured; FldSetUsable of a field drawn,
 *   false then true, pictured, and its usable bit, as DateDif and Z-DOC
 *   call them.
 * * ErrExceptionList, as P_Note's ErrTry uses it: whether it answers a
 *   pointer, what it points to, and that it is the same twice.
 */

#include "probe.h"
#include "picture.h"

UInt16 Crc16(const void *bufP, UInt16 count, UInt16 crc) SYS_TRAP(0xA259);
Err DeleteCategory(DmOpenRef dbR, UInt16 categoryNum) SYS_TRAP(0xA2C7);
DmOpenRef OpenPrefsV10(void) SYS_TRAP(0xA22B);
void EraseList(ListType *listP) SYS_TRAP(0xA1B2);
void SetFieldUsable(FieldType *fldP, Boolean usable) SYS_TRAP(0xA15C);
MemPtr *ExceptionList(void) SYS_TRAP(0xA088);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void crcs(void)
{
    static const Char text[] = "123456789";
    UInt8 bytes[64];
    Int16 i;

    for (i = 0; i < 64; i++)
        bytes[i] = (UInt8)(i * 7 + 3);
    number("Crc16CalcBlock", "123456789 seed 0", Crc16(text, 9, 0));
    number("Crc16CalcBlock", "123456789 seed FFFF", Crc16(text, 9, 0xFFFF));
    number("Crc16CalcBlock", "64 bytes seed 0", Crc16(bytes, 64, 0));
    number("Crc16CalcBlock", "64 bytes seed 1234", Crc16(bytes, 64, 0x1234));
    number("Crc16CalcBlock", "none seed 1234", Crc16(bytes, 0, 0x1234));
    number("Crc16CalcBlock", "one byte seed 0", Crc16(bytes, 1, 0));
}

static void category(void)
{
    LocalID id;
    DmOpenRef db;
    UInt16 i, attr, at;
    MemHandle h;
    Char args[24];

    DmCreateDatabase(0, "ProbeDelCat", 'prbe', 'DATA', false);
    id = DmFindDatabase(0, "ProbeDelCat");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 0; i < 6; i++) {
        at = dmMaxRecordIndex;
        h = DmNewRecord(db, &at, 4);
        DmWrite(MemHandleLock(h), 0, "abcd", 4);
        MemHandleUnlock(h);
        DmReleaseRecord(db, at, true);
        DmRecordInfo(db, at, &attr, 0, 0);
        attr = (attr & ~dmRecAttrCategoryMask) | (i == 1 || i == 4 ? 1 : 2);
        DmSetRecordInfo(db, at, &attr, 0);
    }
    number("DmDeleteCategory", "answer", DeleteCategory(db, 1));
    number("records", "after", DmNumRecords(db));
    for (i = 0; i < DmNumRecords(db); i++) {
        DmRecordInfo(db, i, &attr, 0, 0);
        StrPrintF(args, "record %d", i);
        StrPrintF(probeResult, "%x", attr);
        probe("attr", args, probeResult);
        number("has data", args, DmQueryRecord(db, i) != 0);
    }
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
}

static void prefs(void)
{
    DmOpenRef db = OpenPrefsV10();
    LocalID id;
    UInt16 card;
    Char name[dmDBNameLength];

    number("PrefOpenPreferenceDBV10", "open", db != 0);
    if (db) {
        DmOpenDatabaseInfo(db, &id, 0, 0, &card, 0);
        DmDatabaseInfo(card, id, name, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        probe("PrefOpenPreferenceDBV10", "name", name);
        number("PrefOpenPreferenceDBV10", "closed", DmCloseDatabase(db));
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;
    FieldPtr field;
    MemPtr *list, *again;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    crcs();
    category();
    prefs();

    list = ExceptionList();
    again = ExceptionList();
    number("ErrExceptionList", "a pointer", list != 0);
    number("ErrExceptionList", "the same", list == again);
    number("ErrExceptionList", "points to nil", list && *list == 0);

    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    EraseList((ListType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2)));
    picture("list erased");
    field = (FieldPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3));
    SetFieldUsable(field, false);
    picture("field not usable");
    number("usable", "false", field->attr.usable);
    SetFieldUsable(field, true);
    picture("field usable");
    number("usable", "true", field->attr.usable);
    probeEnd();
    return 0;
}
