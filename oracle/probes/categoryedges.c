/*
 * Categories at their edges, in a database made with app info of the
 * standard categories' size and more, all zero.
 *
 * * `names`: CategorySetName of an unnamed category as "", of one as a
 *   name longer than its place, and of two as the last unique ID comes to
 *   its most, 127; the renamed bits, the names, the IDs and the last after
 *   each; CategoryFind of names had, not had, and empty.
 * * `initialize`: CategoryInitialize from a list of names not there.
 * * `labels`: names cut by CategoryTruncateName at 70, and by
 *   CategorySetTriggerLabel, of widths about that.
 * * `records`: DmMoveCategory to a number past the last category's and from
 *   one, and DmDeleteCategory of a category with records, two of them
 *   deleted already, and of one with none; the records' attributes and the
 *   modification number after each; and DmResizeRecord of an archived one.
 */

#include "probe.h"

#define APP_INFO 300

static DmOpenRef db;
static LocalID id;
static UInt8 *info;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void dump(const Char *when)
{
    probeHex(probeResult, info, 2);
    probe("renamed", when, probeResult);
    probeHex(probeResult, info + 2, 128);
    probe("names 0-7", when, probeResult);
    probeHex(probeResult, info + 258, 18);
    probe("ids", when, probeResult);
}

static void records(const Char *when)
{
    UInt32 modified = 0;
    UInt16 i, attributes;
    UInt8 all[12];

    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &modified, 0, 0, 0, 0);
    number("modification", when, modified);
    for (i = 0; i < DmNumRecords(db); i++) {
        DmRecordInfo(db, i, &attributes, 0, 0);
        all[i] = attributes;
    }
    probeHex(probeResult, all, DmNumRecords(db));
    probe("attributes", when, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char *widths[10] = {
        "Unfiled", "Personal item", "A rather long", "Illiterate ill", "Fourteen wides",
        "Mmmmmmmmm", "Mmmmmmm", "iiiiiiiiiiiiiii", "Business trips", "WWWWWWWWWWWWWWW",
    };
    static const UInt8 categories[8] = { 1, 1, 2, 1, 1, 2, 3, 2 };
    LocalID local;
    MemHandle h;
    UInt8 last = 126;
    Char name[40];
    FormType *form;
    ControlType *trigger;
    UInt16 i, at, attributes;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    DmCreateDatabase(0, "PalmLoomScout", 'pmlo', 'TEST', false);
    id = DmFindDatabase(0, "PalmLoomScout");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    h = DmNewHandle(db, APP_INFO);
    info = MemHandleLock(h);
    DmSet(info, 0, APP_INFO, 0);
    local = MemHandleToLocalID(h);
    DmSetDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, 0, &local, 0, 0, 0);

    probeNote("names");
    CategorySetName(db, 4, "");
    dump("unnamed, empty");
    CategorySetName(db, 2, "Longer than fifteen");
    dump("long");
    DmWrite(info, 274, &last, 1);
    CategorySetName(db, 5, "Five");
    dump("the last ID");
    CategorySetName(db, 6, "Six");
    dump("past it");
    CategorySetName(db, 7, "Seven");
    dump("after that");
    number("CategoryFind", "Six", CategoryFind(db, "Six"));
    number("CategoryFind", "none such", CategoryFind(db, "Eight"));
    number("CategoryFind", "empty", CategoryFind(db, ""));
    number("CategoryFind", "the long one", CategoryFind(db, "Longer than fifteen"));

    probeNote("initialize");
    CategoryInitialize((AppInfoPtr)info, 2799);
    dump("initialize");

    probeNote("labels");
    form = FrmInitForm(2700);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    trigger = (ControlType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2701));
    for (i = 0; i < 10; i++) {
        StrCopy(name, widths[i]);
        number("FntCharsWidth", widths[i], FntCharsWidth(name, StrLen(name)));
        CategoryTruncateName(name, 70);
        probe("CategoryTruncateName", widths[i], name);
        StrCopy(name, widths[i]);
        CategorySetTriggerLabel(trigger, name);
        probe("CategorySetTriggerLabel", widths[i], CtlGetLabel(trigger));
    }

    probeNote("records");
    for (i = 0; i < 8; i++) {
        at = dmMaxRecordIndex;
        DmNewRecord(db, &at, 10 + i);
        attributes = categories[i];
        DmSetRecordInfo(db, at, &attributes, 0);
    }
    DmDeleteRecord(db, 1);
    DmArchiveRecord(db, 3);
    records("made");
    number("resized", "archived", DmResizeRecord(db, 3, 50) != 0);
    records("resized");
    number("DmMoveCategory", "to 0x51", DmMoveCategory(db, 0x51, 3, false));
    records("to 0x51");
    number("DmMoveCategory", "from 17", DmMoveCategory(db, 4, 17, true));
    records("from 17");
    number("DmDeleteCategory", "2", DmDeleteCategory(db, 2));
    records("deleted 2");
    number("DmDeleteCategory", "1", DmDeleteCategory(db, 1));
    records("deleted 1");
    number("DmDeleteCategory", "9", DmDeleteCategory(db, 9));
    records("deleted 9");

    MemPtrUnlock(info);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
