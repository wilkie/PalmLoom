/*
 * FrmSetFocus of each of a form's objects from each other: two fields,
 * the text of each selected before it is left, one that cannot be edited,
 * a button, a list, a table, not editing and editing, a label, and none;
 * and of a form not the active one. After each, FrmGetFocus, and of each
 * field whether it says it has the focus, and its selection; whether the
 * insertion point is enabled, and whether the table is editing; at each
 * section's end the screen by its hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

static FormType *form, *other;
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
    for (id = 3741; id <= 3743; id++) {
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
    *p++ = TblEditing(object(form, 3746)) ? 'E' : '-';
    *p = 0;
    probe("focus", name, probeResult);
}

static void give(UInt16 id, const Char *name)
{
    FrmSetFocus(form, id ? FrmGetObjectIndex(form, id) : noFocus);
    say(name);
}

static void begin(const Char *name)
{
    probeNote(name);
    FrmSetFocus(form, noFocus);
    FldSetSelection(object(form, 3741), 1, 1);
    FldSetSelection(object(form, 3742), 1, 1);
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
    form = FrmInitForm(3740);
    fill(form, 3741, "First");
    fill(form, 3742, "Second");
    fill(form, 3743, "Third");
    table = object(form, 3746);
    TblSetItemStyle(table, 0, 0, textTableItem);
    TblSetItemStyle(table, 1, 0, textTableItem);
    TblSetLoadDataProcedure(table, 0, load);
    TblSetColumnUsable(table, 0, true);
    FrmSetActiveForm(form);
    FrmDrawForm(form);

    begin("fields");
    give(3741, "first");
    FldSetSelection(object(form, 3741), 1, 4);
    give(3741, "first again");
    give(3742, "second");
    FldSetSelection(object(form, 3742), 2, 5);
    give(3743, "not editable");
    give(3741, "first back");
    FldSetSelection(object(form, 3741), 1, 4);
    give(0, "none");
    give(0, "none again");
    picture("fields");

    begin("others from none");
    give(3744, "button");
    give(3745, "list");
    give(3747, "label");

    begin("others from a field");
    give(3741, "first");
    FldSetSelection(object(form, 3741), 1, 4);
    give(3744, "button");
    give(3745, "list");
    give(3747, "label");
    picture("others");
    give(3746, "table");
    picture("table");
    give(3744, "button from table");
    give(3746, "table back");
    give(3742, "second from table");

    begin("table editing");
    give(3746, "table");
    TblGrabFocus(table, 0, 0);
    FldGrabFocus(TblGetCurrentField(table));
    say("grabbed");
    give(3746, "table again");
    give(3745, "list from table");
    picture("released");
    give(3746, "table back");
    TblGrabFocus(table, 1, 0);
    FldGrabFocus(TblGetCurrentField(table));
    give(3741, "first from table");
    picture("first");

    probeNote("inactive");
    other = FrmInitForm(3750);
    fill(other, 3751, "Fourth");
    FrmSetFocus(other, FrmGetObjectIndex(other, 3751));
    probeNumber(probeResult, FrmGetFocus(other));
    probe("other", "field", probeResult);
    FrmSetFocus(other, FrmGetObjectIndex(other, 3752));
    probeNumber(probeResult, FrmGetFocus(other));
    probe("other", "button", probeResult);
    FrmSetFocus(other, noFocus);
    probeNumber(probeResult, FrmGetFocus(other));
    probe("other", "none", probeResult);
    FrmSetFocus(other, FrmGetObjectIndex(other, 3752));
    probeNumber(probeResult, FrmGetFocus(other));
    probe("other", "button from none", probeResult);
    say("the active form's");
    FrmDeleteForm(other);

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
