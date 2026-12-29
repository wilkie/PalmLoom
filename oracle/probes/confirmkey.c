/*
 * The confirming key, vchrConfirm, given to FrmHandleEvent by a program:
 * with nothing focused, with the focus in a field, with a table's text
 * edited; what is answered, whether the focus and the editing are ended,
 * and the form's own focus after. Then twice with a default button, which
 * the key presses. The form is in confirmkey.rcp.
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
        answer = FrmHandleEvent(FrmGetActiveForm(), &e);
        number("FrmHandleEvent", name, answer);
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
    number("FrmGetFocus", name, (Int16)FrmGetFocus(FrmGetActiveForm()));
    /* The insertion point's blink is the clock's. */
    InsPtEnable(false);
    picture(name);
    InsPtEnable(on);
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
    FrmDrawForm(form);
    state("drawn");
    key("nothing focused", vchrConfirm, commandKeyMask);
    tap("field", "tap 40 106 after 100");
    key("field confirmed", vchrConfirm, commandKeyMask);
    key("field again", vchrConfirm, commandKeyMask);
    tap("text", "tap 60 23 after 100");
    key("typed", 'q', 0);
    key("text confirmed", vchrConfirm, commandKeyMask);
    key("text again", vchrConfirm, commandKeyMask);
    /* The form's defaultButton. */
    ((UInt16 *)form)[28] = 2303;
    tap("text, a button", "tap 60 45 after 100");
    key("text, pressed", vchrConfirm, commandKeyMask);
    key("pressed", vchrConfirm, commandKeyMask);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
