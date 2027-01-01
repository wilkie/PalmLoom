/*
 * A field whose text is a record's, as Memo Pad's is, with the storage
 * full: text put in and typed past what its chunk holds, and over a
 * selection, the system's alert each time; and again with room.
 */

#include "probe.h"
#include "picture.h"

static DmOpenRef memos, filling;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void state(const Char *args, FieldType *field)
{
    UInt16 first, last;
    UInt32 changes = 0;
    UInt16 attributes = 0;

    probe("FldGetTextPtr", args, FldGetTextPtr(field));
    number("FldGetInsPtPosition", args, FldGetInsPtPosition(field));
    FldGetSelection(field, &first, &last);
    number("selected from", args, first);
    number("selected to", args, last);
    number("FldGetTextAllocatedSize", args, FldGetTextAllocatedSize(field));
    number("MemHandleSize", args, MemHandleSize(DmQueryRecord(memos, 0)));
    DmRecordInfo(memos, 0, &attributes, 0, 0);
    number("attributes", args, attributes);
    {
        LocalID id = DmFindDatabase(0, "PLmemo");

        DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &changes, 0, 0, 0, 0);
    }
    number("modification number", args, changes);
}

/* The events that come till it is quiet. */
static void events(const Char *name, FormType *form)
{
    static Char kinds[120];
    Char *p = kinds;
    EventType e;
    Int16 quiet = 12;

    while (quiet > 0) {
        EvtGetEvent(&e, 5);
        if (e.eType == nilEvent) {
            quiet--;
            continue;
        }
        if (SysHandleEvent(&e))
            continue;
        if (p < kinds + 100) {
            p = probeNumber(p, e.eType);
            *p++ = ' ';
        }
        FrmHandleEvent(form, &e);
    }
    *p = 0;
    probe("events", name, kinds);
}

static void tried(const Char *args, FormType *form, FieldType *field, Boolean full)
{
    static const Char words[] = "and some more words than it has room for";

    if (full)
        probe("pen", "tap 20 143 after 1500", "150");
    number("FldInsert", args, FldInsert(field, words, 40));
    picture(args);
    events(args, form);
    state(args, field);
    FldSetSelection(field, 0, 4);
    if (full)
        probe("pen", "tap 20 143 after 1500", "150");
    number("FldInsert, over a selection", args, FldInsert(field, words, 40));
    events("over a selection", form);
    state("over a selection", field);
    FldSetSelection(field, 3, 3);
    if (full)
        probe("pen", "tap 20 143 after 1500", "150");
    EvtEnqueueKey('Z', 0, 0);
    events("typed", form);
    picture("typed");
    state("typed", field);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    FieldType *field;
    MemHandle h;
    UInt16 at = 0, size;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    DmCreateDatabase(0, "PLmemo", 'PLpr', 'memo', false);
    memos = DmOpenDatabase(0, DmFindDatabase(0, "PLmemo"), dmModeReadWrite);
    h = DmNewRecord(memos, &at, 12);
    DmWrite(MemHandleLock(h), 0, "Milk, bread", 12);
    MemHandleUnlock(h);
    form = FrmInitForm(1800);
    FrmSetActiveForm(form);
    field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1801));
    FldSetTextHandle(field, h);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1801));
    DmCreateDatabase(0, "PLfill", 'PLpr', 'fill', false);
    filling = DmOpenDatabase(0, DmFindDatabase(0, "PLfill"), dmModeReadWrite);
    for (size = 60000; size >= 2; size = size > 8 ? size / 2 : size - 2) {
        for (;;) {
            at = dmMaxRecordIndex;
            if (!DmNewRecord(filling, &at, size))
                break;
        }
    }
    events("before", form);
    state("before", field);
    tried("full", form, field, true);
    DmRemoveRecord(filling, 1);
    tried("with room", form, field, false);
    FldSetTextHandle(field, 0);
    probeEnd();
    return 0;
}
