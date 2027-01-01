/*
 * More of what no recording reached: a field's text dragged over and back to
 * where the drag began; a label of a table tapped and left while another is
 * selected; a table not to be edited handed a pen down; a table's row grown
 * by lines put in at once, till rows are taken off its top, and made shorter
 * again; ErrLongJump called itself; and what is fatal of a table with the
 * focus, a form with no handler, FrmActiveState, the clipboard's formats, a
 * chunk of no size, a form returned to that is not there, and an event queue
 * that is full. The form is in unrun3.rcp.
 */

#include "alerts.h"
#include "picture.h"

static MemHandle texts[4];

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void *object(FormType *form, UInt16 id)
{
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static Err load(void *t, Int16 row, Int16 column, Boolean editable, MemHandle *text,
                Int16 *offset, Int16 *size, FieldType *f)
{
    *text = texts[row];
    *offset = 0;
    *size = (Int16)MemHandleSize(texts[row]);
    return 0;
}

/* The events that come, handed to the form, till it has been quiet; their kinds but nil's. */
static void events(const Char *name, FormType *form, Int16 quiet)
{
    static Char kinds[120];
    Char *p = kinds;
    EventType e;

    while (quiet > 0) {
        EvtGetEvent(&e, 2);
        if (e.eType == nilEvent) {
            quiet--;
            continue;
        }
        if (p < kinds + 100 && e.eType != penMoveEvent) {
            p = probeNumber(p, e.eType);
            *p++ = ' ';
        }
        FrmHandleEvent(form, &e);
    }
    *p = 0;
    probe("events", name, kinds);
}

static void selection(const Char *name, FieldType *f)
{
    UInt16 from = 99, to = 99;
    Char *p;

    FldGetSelection(f, &from, &to);
    p = probeNumber(probeResult, from);
    *p++ = ' ';
    p = probeNumber(p, to);
    *p++ = ' ';
    probeNumber(p, FldGetInsPtPosition(f));
    probe("selection", name, probeResult);
}

static void fieldDragged(FormType *form)
{
    FieldType *f = (FieldType *)object(form, 1201);

    FldInsert(f, "hello wide world", 16);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1201));
    probe("pen", "stroke 20,26 60,26 after 100", "600");
    events("dragged", form, 60);
    selection("dragged", f);
    probe("pen", "stroke 30,26 70,26 30,26 after 100", "1000");
    events("dragged and back", form, 80);
    InsPtEnable(false);
    selection("dragged and back", f);
    picture("dragged and back");
    FrmSetFocus(form, noFocus);
}

static void labels(FormType *form)
{
    static Char *const names[] = { "one", "two", "three", "four" };
    TableType *t = (TableType *)object(form, 1301);
    EventType e;
    Int16 i, row = 9, column = 9;

    for (i = 0; i < 4; i++) {
        TblSetItemStyle(t, i, 0, labelTableItem);
        TblSetItemPtr(t, i, 0, names[i]);
        TblSetRowHeight(t, i, 11);
    }
    TblSetColumnUsable(t, 0, true);
    TblDrawTable(t);
    TblSelectItem(t, 0, 0);
    picture("selected");
    probe("pen", "stroke 20,140 150,140 after 100", "600");
    events("left", form, 60);
    picture("left");
    number("TblGetSelection", "left", TblGetSelection(t, &row, &column));
    number("row", "left", row);
    /* Its attributes' editable bit. */
    ((UInt16 *)t)[5] &= ~0x4000;
    MemSet(&e, sizeof e, 0);
    e.eType = penDownEvent;
    e.screenX = 20;
    e.screenY = 140;
    number("TblHandleEvent", "not editable", TblHandleEvent(t, &e));
    events("not editable", form, 5);
    picture("not editable");
}

static void tableRows(const Char *name, TableType *t)
{
    Char *p = probeResult;
    Int16 i;

    for (i = 0; i < 4; i++) {
        p = probeNumber(p, TblGetRowHeight(t, i));
        *p++ = ' ';
        p = probeNumber(p, TblRowInvalid(t, i));
        *p++ = ' ';
        p = probeNumber(p, TblRowUsable(t, i));
        *p++ = ' ';
    }
    *p = 0;
    probe("rows", name, probeResult);
    InsPtEnable(false);
    picture(name);
}

static void grown(FormType *form)
{
    TableType *t = (TableType *)object(form, 1101);
    FieldType *f;
    Int16 i;

    for (i = 0; i < 4; i++) {
        texts[i] = MemHandleNew(8);
        StrCopy((Char *)MemHandleLock(texts[i]), "row");
        ((Char *)MemHandleLock(texts[i]))[3] = 0;
        MemHandleUnlock(texts[i]);
        MemHandleUnlock(texts[i]);
        TblSetItemStyle(t, i, 0, textTableItem);
        TblSetRowHeight(t, i, 11);
        TblSetRowID(t, i, i + 10);
    }
    TblSetColumnUsable(t, 0, true);
    TblSetLoadDataProcedure(t, 0, (TableLoadDataFuncType *)load);
    TblDrawTable(t);
    TblGrabFocus(t, 2, 0);
    f = TblGetCurrentField(t);
    FldGrabFocus(f);
    FldInsert(f, "a\nb\nc\nd\ne", 9);
    tableRows("put in", t);
    events("put in", form, 8);
    tableRows("to the other table", t);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1101));
    FldInsert(f, "f\n", 2);
    events("put in, the focus its", form, 8);
    tableRows("grown", t);
    FldDelete(f, 0, 8);
    events("taken out", form, 8);
    tableRows("shorter", t);
    FldDelete(f, 0, 2);
    events("taken out again", form, 8);
    tableRows("shortest", t);
}

static void jumped(void)
{
    ErrJumpBuf buffer;
    static Int16 times;
    Int16 answer = ErrSetJump(buffer);

    number("ErrSetJump", "ErrLongJump", answer);
    if (times++ < 2)
        ErrLongJump(buffer, times == 1 ? 5 : 0);
    number("times", "ErrLongJump", times);
}

static void fatal(FormType *form)
{
    static UInt8 state[40];
    TableType *t = (TableType *)object(form, 1101);
    EventType e;
    UInt16 length = 0;
    Int16 i;

    ALERTS("TblGrabFocus", "with the focus", (TblGrabFocus(t, 1, 0), 0));
    MemSet(&e, sizeof e, 0);
    e.eType = nilEvent;
    ALERTS("FrmDispatchEvent", "no handler", FrmDispatchEvent(&e));
    ALERTS("FrmActiveState", "nil", FrmActiveState(0, true));
    ALERTS("FrmActiveState", "not kept", FrmActiveState((FormActiveStateType *)state, false));
    ALERTS("ClipboardAddItem", "format 7", (ClipboardAddItem((ClipboardFormatType)7, "x", 1), 0));
    ALERTS("ClipboardGetItem", "format 7", ClipboardGetItem((ClipboardFormatType)7, &length) != 0);
    ALERTS("MemPtrNew", "0", MemPtrNew(0) != 0);
    TblReleaseFocus(t);
    ALERTS("FrmReturnToForm", "9999", (FrmReturnToForm(9999), 0));
    number("FrmGetActiveForm", "9999", FrmGetActiveForm() != 0);
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    while (EvtEventAvail())
        EvtGetEvent(&e, 0);
    MemSet(&e, sizeof e, 0);
    e.eType = 0x6000;
    for (i = 0; i < 12; i++)
        ALERTS("EvtAddEventToQueue", "", (EvtAddEventToQueue(&e), i));
    /* Last: thrown out of, it leaves a window to be entered that is gone. */
    ALERTS("FrmReturnToForm", "0", (FrmReturnToForm(0), 0));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    fieldDragged(form);
    labels(form);
    grown(form);
    jumped();
    alertsOpen();
    fatal(form);
    alertsClose();
    probeEnd();
    return 0;
}
