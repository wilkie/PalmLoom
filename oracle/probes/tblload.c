/*
 * A table of a text with no load routine, a text, a number and a text with
 * a note, the routine of the others' giving a handle, giving none,
 * answering an error with a handle, or setting the field's text itself.
 * Under each the table is drawn; each item given TblGrabFocus, pictured by
 * hash (picture.h), and let go; and the first two tapped by the host. The
 * number, which TblReleaseFocus leaves editing, is made a text to let go.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static TableType *table;
static MemHandle text, other;
static UInt16 mode, loads;

static Err load(void *of, Int16 row, Int16 column, Boolean editing,
    MemHandle *handle, Int16 *offset, Int16 *size, FieldType *field)
{
    loads++;
    *handle = NULL;
    *offset = 0;
    *size = 0;
    if (mode == 1)
        return errNone;
    if (mode == 3) {
        FldSetTextHandle(field, other);
        return errNone;
    }
    *handle = text;
    *offset = 0;
    *size = MemHandleSize(text);
    return mode == 2 ? 5 : errNone;
}

static void say(const Char *name)
{
    UInt16 start, end;
    FieldAttrType attr;
    FieldType *field = TblGetCurrentField(table);
    Char *p = probeNumber(probeResult, loads);

    loads = 0;
    *p++ = ' ';
    *p++ = TblEditing(table) ? 'E' : '-';
    *p++ = InsPtEnabled() ? 'I' : '-';
    if (field) {
        FldGetSelection(field, &start, &end);
        FldGetAttributes(field, &attr);
        *p++ = ' ';
        *p++ = attr.hasFocus ? 'F' : '-';
        p = probeNumber(p, start);
        *p++ = '.';
        p = probeNumber(p, end);
        *p++ = ' ';
        p = probeNumber(p, FldGetTextLength(field));
        *p++ = ' ';
        *p++ = !FldGetTextHandle(field) ? '-' : FldGetTextHandle(field) == text ? 'T' : 'O';
    }
    *p = 0;
    probe("table", name, probeResult);
}

static void named(Char *what, const Char *name, const Char *rest)
{
    StrCopy(what, name);
    StrCat(what, ", ");
    StrCat(what, rest);
}

static void grab(const Char *name, const Char *item, Int16 column)
{
    Char what[60], done[60];

    named(what, name, item);
    TblGrabFocus(table, 1, column);
    picture(what);
    say(what);
    TblReleaseFocus(table);
    named(done, what, "let go");
    say(done);
    if (TblEditing(table)) {
        TblSetItemStyle(table, 1, column, textTableItem);
        TblReleaseFocus(table);
        TblSetItemStyle(table, 1, column, numericTableItem);
        say(done);
    }
}

static void tap(const Char *point, const Char *name, const Char *item)
{
    EventType event;
    UInt32 until = TimGetTicks() + 70;
    Char args[40], what[60];

    named(what, name, item);
    StrCopy(args, "tap ");
    StrCat(args, point);
    StrCat(args, " after 200");
    probe("pen", args, "100");
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        FrmHandleEvent(form, &event);
        if (event.eType == nilEvent || event.eType == penMoveEvent || event.eType == winEnterEvent
            || event.eType == winExitEvent)
            continue;
        probeNumber(probeResult, event.eType);
        probe("event", what, probeResult);
    }
    say(what);
    TblReleaseFocus(table);
    FrmSetFocus(form, noFocus);
}

static void each(const Char *name, UInt16 of)
{
    probeNote(name);
    mode = of;
    TblMarkTableInvalid(table);
    TblRedrawTable(table);
    picture(name);
    say(name);
    grab(name, "no routine", 0);
    grab(name, "text", 1);
    grab(name, "number", 2);
    grab(name, "note", 3);
    tap("10 45", name, "no routine tapped");
    tap("50 45", name, "text tapped");
    picture("after");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 row, column;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    text = MemHandleNew(6);
    StrCopy(MemHandleLock(text), "Words");
    MemHandleUnlock(text);
    other = MemHandleNew(4);
    StrCopy(MemHandleLock(other), "Own");
    MemHandleUnlock(other);
    form = FrmInitForm(3800);
    table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3801));
    for (row = 0; row < 3; row++) {
        TblSetItemStyle(table, row, 0, textTableItem);
        TblSetItemStyle(table, row, 1, textTableItem);
        TblSetItemStyle(table, row, 2, numericTableItem);
        TblSetItemInt(table, row, 2, row + 3);
        TblSetItemStyle(table, row, 3, textWithNoteTableItem);
    }
    for (column = 0; column < 4; column++) {
        TblSetColumnUsable(table, column, true);
        if (column)
            TblSetLoadDataProcedure(table, column, load);
    }
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");

    each("a handle", 0);
    each("nothing", 1);
    each("an error", 2);
    each("its own", 3);

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
