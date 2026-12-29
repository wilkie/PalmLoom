/*
 * A form's objects of each kind tapped by the host after a field or a
 * table's text has the focus: two fields, one that cannot be edited, a
 * button, a list, a scroll bar, a table's text and its part with no rows,
 * a button behind that part, a label and nothing. After each, the events
 * of the objects there were, FrmGetFocus, of each field whether it says it
 * has the focus, and its selection; whether the insertion point is
 * enabled, and whether the table is editing; as the table's text is
 * saved, that. At each section's end the screen by its hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static MemHandle text;

static void *object(FormType *of, UInt16 id)
{
    return FrmGetObjectPtr(of, FrmGetObjectIndex(of, id));
}

static Err load(void *table, Int16 row, Int16 column, Boolean editing,
    MemHandle *handle, Int16 *offset, Int16 *size, FieldType *field)
{
    *handle = text;
    *offset = 0;
    *size = MemHandleSize(text);
    return errNone;
}

static void fill(FormType *of, UInt16 id, const Char *words)
{
    MemHandle handle = MemHandleNew(StrLen(words) + 1);

    StrCopy(MemHandleLock(handle), words);
    MemHandleUnlock(handle);
    FldSetTextHandle(object(of, id), handle);
}

static void say(const Char *name)
{
    FieldAttrType attr;
    UInt16 start, end, id;
    Char *p;

    p = probeNumber(probeResult, FrmGetFocus(form));
    for (id = 3761; id <= 3763; id++) {
        FldGetAttributes(object(form, id), &attr);
        FldGetSelection(object(form, id), &start, &end);
        *p++ = ' ';
        *p++ = attr.hasFocus ? 'F' : '-';
        p = probeNumber(p, start);
        *p++ = '.';
        p = probeNumber(p, end);
    }
    *p++ = ' ';
    *p++ = InsPtEnabled() ? 'I' : '-';
    *p++ = TblEditing(object(form, 3766)) ? 'E' : '-';
    *p = 0;
    probe("focus", name, probeResult);
}

static Boolean saved(void *table, Int16 row, Int16 column)
{
    probeNumber(probeResult, row);
    probe("saved", "row", probeResult);
    return false;
}

static void tap(const Char *point, const Char *name)
{
    EventType event;
    UInt32 until = TimGetTicks() + 70;
    Boolean handled;
    Char args[40], *p;

    StrCopy(args, "tap ");
    StrCat(args, point);
    StrCat(args, " after 200");
    probe("pen", args, "100");
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        handled = FrmHandleEvent(form, &event);
        if (event.eType == nilEvent || event.eType == penMoveEvent || event.eType == winEnterEvent
            || event.eType == winExitEvent)
            continue;
        p = probeNumber(probeResult, event.eType);
        *p++ = ' ';
        probeNumber(p, handled);
        probe("event", name, probeResult);
    }
    say(name);
}

static void begin(const Char *name)
{
    probeNote(name);
    FrmSetFocus(form, FrmGetObjectIndex(form, 3762));
    FrmSetFocus(form, FrmGetObjectIndex(form, 3761));
    FldSetSelection(object(form, 3761), 1, 4);
    say("begun");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    TableType *table;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    text = MemHandleNew(8);
    StrCopy(MemHandleLock(text), "Words");
    MemHandleUnlock(text);
    form = FrmInitForm(3760);
    fill(form, 3761, "First");
    fill(form, 3762, "Second");
    fill(form, 3763, "Third");
    table = object(form, 3766);
    TblSetItemStyle(table, 0, 0, textTableItem);
    TblSetItemStyle(table, 1, 0, textTableItem);
    TblSetLoadDataProcedure(table, 0, load);
    TblSetColumnUsable(table, 0, true);
    FrmSetActiveForm(form);
    FrmDrawForm(form);

    TblSetSaveDataProcedure(table, 0, saved);

    begin("from a field");
    tap("90 42", "button");
    tap("20 58", "list");
    tap("155 24", "scroll bar");
    tap("20 135", "nothing");
    tap("110 114", "behind the table");
    picture("table");
    begin("to another");
    tap("90 26", "second");
    tap("20 42", "not editable");
    tap("20 26", "first");
    picture("fields");

    begin("table edited");
    tap("20 90", "text");
    tap("20 100", "other row");
    tap("90 26", "second");
    tap("20 90", "text again");
    tap("20 58", "list");
    tap("20 90", "text a third time");
    tap("155 24", "scroll bar");
    tap("20 90", "text a fourth time");
    tap("20 135", "nothing");
    tap("110 114", "behind the table");
    tap("90 42", "button");
    picture("released");

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
