/*
 * TblHandleEvent and FldHandleEvent called by a program that never calls
 * FrmHandleEvent: a table of labels and text given each event as it comes,
 * and what it answers: a nil event and others not a table's; keys with
 * nothing edited; the pen on a label, on a text item, the keys typed, the
 * pen on another text item, on none; the next field's key, and the
 * confirming one, which ends the editing. Then the field: a nil event, a
 * key without the focus, which it takes; the pen, which it takes wherever
 * it is, what comes of it, keys with it. What a field answers of the pen
 * is the caller's own register, and is not recorded. Last, TblSelectItem of a
 * row not usable, of one below the table's foot, and of one shown after.
 * The form is in tblhandle.rcp.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static MemHandle texts[6];
static TableType *table;
static FieldType *field;
static Boolean toField;

static Err load(void *t, Int16 row, Int16 column, Boolean editable, MemHandle *text,
                Int16 *offset, Int16 *size, FieldType *f)
{
    *text = texts[row];
    *offset = 0;
    *size = (Int16)MemHandleSize(texts[row]);
    return 0;
}

static Boolean save(void *t, Int16 row, Int16 column)
{
    number("saved", "row", row);
    return false;
}

/* Each event but nil ones given to the table or the field. */
static void events(const Char *name)
{
    EventType e;
    Int16 quiet = 0, i, x, y;
    Boolean down, answer;

    for (i = 0; i < 400 && quiet < 20; i++) {
        EvtGetEvent(&e, 2);
        EvtGetPen(&x, &y, &down);
        if (e.eType == nilEvent) {
            if (!down)
                quiet++;
            continue;
        }
        quiet = 0;
        number("event", name, e.eType);
        if (toField) {
            answer = FldHandleEvent(field, &e);
            if (e.eType != penDownEvent)
                number("FldHandleEvent", name, answer);
        } else {
            answer = TblHandleEvent(table, &e);
            number("TblHandleEvent", name, answer);
        }
    }
}

static void state(const Char *name)
{
    Boolean on = InsPtEnabled();
    Int16 row = -9, column = -9;

    number("TblGetSelection", name, TblGetSelection(table, &row, &column));
    number("row", name, row);
    number("column", name, column);
    number("TblEditing", name, TblEditing(table));
    number("focus", name, table->currentField.attr.hasFocus);
    number("the field's focus", name, field->attr.hasFocus);
    number("insertion point", name, on);
    /* The insertion point's blink is the clock's. */
    InsPtEnable(false);
    picture(name);
    InsPtEnable(on);
}

static void made(const Char *name, UInt16 type)
{
    EventType e;

    MemSet(&e, sizeof e, 0);
    e.eType = type;
    number("TblHandleEvent, made", name, TblHandleEvent(table, &e));
    number("FldHandleEvent, made", name, FldHandleEvent(field, &e));
}

static void tap(const Char *name, const Char *stroke)
{
    probeNote(name);
    probe("pen", stroke, "100");
    events(name);
    state(name);
}

static void key(const Char *name, UInt16 chr, UInt16 modifiers)
{
    probeNote(name);
    EvtEnqueueKey(chr, 0, modifiers);
    events(name);
    state(name);
}

static void select(const Char *name, Int16 row, Int16 column)
{
    probeNote(name);
    TblSelectItem(table, row, column);
    state(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    Int16 row;
    Char *p;
    static Char *labels[6] = {"La", "Lb", "Lc", "Ld", "Le", "Lf"};

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2300);
    FrmSetActiveForm(form);
    table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2301));
    field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2302));
    for (row = 0; row < 6; row++) {
        texts[row] = MemHandleNew(4);
        p = MemHandleLock(texts[row]);
        StrCopy(p, "ab ");
        MemHandleUnlock(texts[row]);
        TblSetItemStyle(table, row, 0, labelTableItem);
        TblSetItemPtr(table, row, 0, labels[row]);
        TblSetItemStyle(table, row, 1, textTableItem);
        TblSetRowHeight(table, row, 11);
        TblSetRowUsable(table, row, row != 3);
    }
    TblSetColumnUsable(table, 0, true);
    TblSetColumnUsable(table, 1, true);
    TblSetColumnSpacing(table, 0, 1);
    TblSetLoadDataProcedure(table, 1, load);
    TblSetSaveDataProcedure(table, 1, save);
    made("not drawn", nilEvent);
    FrmDrawForm(form);
    state("drawn");
    made("nil", nilEvent);
    made("pen up", penUpEvent);
    made("frmUpdateEvent", frmUpdateEvent);
    made("menuEvent", menuEvent);
    made("appStopEvent", appStopEvent);
    made("tblSelectEvent", tblSelectEvent);
    key("key, none edited", 'x', 0);
    tap("label", "tap 10 23 after 100");
    tap("text", "tap 60 23 after 100");
    key("typed", 'q', 0);
    key("command", pageDownChr, commandKeyMask);
    tap("other text", "tap 60 45 after 100");
    key("typed there", 'z', 0);
    tap("nowhere", "tap 130 140 after 100");
    key("next field", vchrNextField, commandKeyMask);
    key("confirm", vchrConfirm, commandKeyMask);
    key("confirm again", vchrConfirm, commandKeyMask);
    tap("text again", "tap 60 23 after 100");
    TblReleaseFocus(table);
    state("released");

    toField = true;
    key("field, no focus", 'x', 0);
    tap("field", "tap 40 106 after 100");
    key("field typed", 'w', 0);
    key("field command", pageDownChr, commandKeyMask);
    tap("off the field", "tap 130 140 after 100");
    FldReleaseFocus(field);
    state("field released");

    select("row not usable", 3, 0);
    select("shown", 1, 0);
    select("below the foot", 5, 0);
    select("text not usable", 3, 1);
    TblUnhighlightSelection(table);
    state("unhighlighted");
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
