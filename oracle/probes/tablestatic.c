/*
 * TblSetRowStaticHeight: a table of three text items, the first in a row of
 * static height and the second not, each tapped and typed in past its
 * line's end, then the first's row made not static and typed in again. The
 * events of a field's height, the rows' heights, the field's attribute, its
 * text's length, and a picture. The form is in tablestatic.rcp.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static MemHandle texts[3];

static TableType *theTable(void)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2201));
}

static Err load(void *table, Int16 row, Int16 column, Boolean editable, MemHandle *text,
                Int16 *offset, Int16 *size, FieldType *field)
{
    *text = texts[row];
    *offset = 0;
    *size = (Int16)MemHandleSize(texts[row]);
    return 0;
}

static void events(const Char *name)
{
    EventType e;
    Int16 quiet = 0, i, x, y, grown = 0;
    Boolean down;

    for (i = 0; i < 400 && quiet < 20; i++) {
        EvtGetEvent(&e, 2);
        EvtGetPen(&x, &y, &down);
        if (e.eType == nilEvent) {
            if (!down)
                quiet++;
            continue;
        }
        quiet = 0;
        if (e.eType == fldHeightChangedEvent)
            grown++;
        if (!SysHandleEvent(&e))
            FrmHandleEvent(FrmGetActiveForm(), &e);
    }
    number("heights changed", name, grown);
}

static void state(const Char *name)
{
    TableType *t = theTable();
    FieldType *f = TblGetCurrentField(t);
    Char *p = probeResult;
    Int16 row;

    for (row = 0; row < 3; row++) {
        p = probeNumber(p, TblGetRowHeight(t, row));
        *p++ = ' ';
    }
    p[-1] = 0;
    probe("row heights", name, probeResult);
    if (f) {
        number("dynamic", name, f->attr.dynamicSize);
        number("text", name, FldGetTextLength(f));
        number("scrolled", name, FldGetScrollPosition(f));
    }
    /* The insertion point's blink is the clock's. */
    InsPtEnable(false);
    picture(name);
    InsPtEnable(true);
}

static void type(const Char *name, const Char *stroke)
{
    const Char *c;

    probeNote(name);
    probe("pen", stroke, "100");
    events(name);
    for (c = "one two three four five six seven"; *c; c++) {
        EvtEnqueueKey(*c, 0, 0);
        if (*c == ' ')
            events(name);
    }
    events(name);
    state(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    TableType *t;
    Int16 row;
    Char *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2200);
    FrmSetActiveForm(form);
    t = theTable();
    for (row = 0; row < 3; row++) {
        texts[row] = MemHandleNew(4);
        p = MemHandleLock(texts[row]);
        StrCopy(p, "ab ");
        MemHandleUnlock(texts[row]);
        TblSetItemStyle(t, row, 0, textTableItem);
        TblSetRowHeight(t, row, 11);
        TblSetRowUsable(t, row, true);
    }
    TblSetColumnUsable(t, 0, true);
    TblSetLoadDataProcedure(t, 0, load);
    TblSetRowStaticHeight(t, 0, true);
    FrmDrawForm(form);
    state("drawn");
    type("static", "tap 50 23 after 100");
    type("not static", "tap 50 34 after 100");
    TblReleaseFocus(t);
    TblSetRowStaticHeight(t, 0, false);
    type("no longer", "tap 50 23 after 100");
    TblReleaseFocus(t);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
