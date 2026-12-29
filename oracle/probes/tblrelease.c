/*
 * A table twenty in from its form's left, of a check box, a number, a
 * check box, a text and a number, each text edited by TblGrabFocus and let
 * go by TblReleaseFocus: with the columns said to show editing as they
 * come, then all, none, only the second, the first and third, those after
 * the text, and the first not usable; with the items' font large. Pictured
 * by hash (picture.h) while edited and after. What the save routine sees
 * of the field, its text selected before, and its answer, false and true,
 * the numbers changed and their rows said invalid by it.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static TableType *table;
static MemHandle text;
static Boolean answer, change;

static void say(const Char *name)
{
    UInt16 start, end;
    Int16 row, column;
    FieldAttrType attr;
    FieldType *field = TblGetCurrentField(table);
    Char *p = probeResult;

    *p++ = TblEditing(table) ? 'E' : '-';
    *p++ = InsPtEnabled() ? 'I' : '-';
    if (TblGetSelection(table, &row, &column)) {
        *p++ = ' ';
        p = probeNumber(p, row);
        *p++ = '.';
        p = probeNumber(p, column);
    }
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
    }
    *p = 0;
    probe("table", name, probeResult);
}

static Err load(void *of, Int16 row, Int16 column, Boolean editing,
    MemHandle *handle, Int16 *offset, Int16 *size, FieldType *field)
{
    *handle = text;
    *offset = 0;
    *size = MemHandleSize(text);
    return errNone;
}

static Boolean save(void *of, Int16 row, Int16 column)
{
    say("saving");
    if (change) {
        TblSetItemInt(table, 1, 1, TblGetItemInt(table, 1, 1) + 1);
        TblSetItemInt(table, 2, 1, TblGetItemInt(table, 2, 1) + 1);
        TblMarkRowInvalid(table, 1);
    }
    return answer;
}

static void edit(const Char *name, Int16 row)
{
    Char what[40];

    TblGrabFocus(table, row, 3);
    picture(name);
    say(name);
    TblReleaseFocus(table);
    StrCopy(what, name);
    StrCat(what, ", let go");
    picture(what);
    say(what);
}

static void indicators(UInt16 of)
{
    UInt16 i;

    for (i = 0; i < 5; i++)
        TblSetColumnEditIndicator(table, i, (of >> i) & 1);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 row, column;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    text = MemHandleNew(6);
    StrCopy(MemHandleLock(text), "Words");
    MemHandleUnlock(text);
    form = FrmInitForm(3780);
    table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3781));
    for (row = 0; row < 3; row++) {
        for (column = 0; column < 5; column++)
            TblSetItemStyle(table, row, column,
                column == 3 ? textTableItem : column & 1 || column == 4 ? numericTableItem : checkboxTableItem);
        TblSetItemInt(table, row, 0, 1);
        TblSetItemInt(table, row, 1, row + 3);
        TblSetItemInt(table, row, 2, 0);
        TblSetItemInt(table, row, 4, row + 6);
    }
    TblSetRowHeight(table, 2, 18);
    for (column = 0; column < 5; column++)
        TblSetColumnUsable(table, column, true);
    TblSetColumnSpacing(table, 0, 3);
    TblSetLoadDataProcedure(table, 3, load);
    TblSetSaveDataProcedure(table, 3, save);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");

    probeNote("indicators");
    edit("as they come", 0);
    indicators(0x1F);
    edit("all", 0);
    indicators(0);
    edit("none", 0);
    indicators(0x02);
    edit("second", 1);
    indicators(0x05);
    edit("first and third", 1);
    indicators(0x10);
    edit("after", 1);
    indicators(0x07);
    TblSetColumnUsable(table, 0, false);
    edit("first not usable", 1);
    TblSetColumnUsable(table, 0, true);
    for (column = 0; column < 5; column++)
        TblSetItemFont(table, 2, column, largeFont);
    edit("large", 2);

    probeNote("saved");
    TblGrabFocus(table, 0, 3);
    FldDrawField(TblGetCurrentField(table));
    FldGrabFocus(TblGetCurrentField(table));
    FldSetSelection(TblGetCurrentField(table), 1, 4);
    say("selected");
    picture("selected");
    change = true;
    TblReleaseFocus(table);
    say("answered false");
    picture("answered false");
    answer = true;
    TblGrabFocus(table, 0, 3);
    TblReleaseFocus(table);
    say("answered true");
    picture("answered true");
    TblReleaseFocus(table);
    say("let go again");

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
