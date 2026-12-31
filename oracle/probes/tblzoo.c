/*
 * 8 tables, their columns, rows, and each item's style, value and font
 * made in a pseudo-random order, seed 1: each
 * drawn, and then given 6 changes: an item selected or let go, rows
 * marked invalid, drawn again, usable or not, of another height, taken
 * out and put in, a column hidden, spaced, an item's value. After each the
 * selection and each row's bounds; and the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static TableType *table;
static ListType *list;
static UInt16 step, columns;

static const Char *const words[] = {"One", "gypsy", "A longer text than fits", "", "Fifth"};

static void drawn(void *t, Int16 row, Int16 column, RectangleType *bounds)
{
    Char text[8];

    StrPrintF(text, "%d.%d", row, column);
    WinDrawChars(text, StrLen(text), bounds->topLeft.x, bounds->topLeft.y);
}

static Err load(void *t, Int16 row, Int16 column, Boolean editable, MemHandle *text, Int16 *offset,
    Int16 *size, FieldType *field)
{
    const Char *word = words[(row + column) % 5];
    MemHandle h = MemHandleNew(40);

    StrCopy(MemHandleLock(h), word);
    MemHandleUnlock(h);
    *text = h;
    *offset = 0;
    *size = 40;
    return 0;
}

static void begin(UInt16 id)
{
    form = FrmInitForm(id);
    FrmSetActiveForm(form);
    table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id + 1));
    list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id + 2));
}

static void item(Int16 row, Int16 column, TableItemStyleType style, Int16 value, FontID font)
{
    TblSetItemStyle(table, row, column, style);
    TblSetItemInt(table, row, column, value);
    TblSetItemFont(table, row, column, font);
    if (style == labelTableItem)
        TblSetItemPtr(table, row, column, (void *) words[value]);
    if (style == popupTriggerTableItem)
        TblSetItemPtr(table, row, column, list);
}

static void row(Int16 row, Coord height, Boolean usable, Boolean selectable)
{
    TblSetRowHeight(table, row, height);
    TblSetRowUsable(table, row, usable);
    TblSetRowSelectable(table, row, selectable);
}

static void state(const Char *what)
{
    Int16 r, c;
    RectangleType b;
    Char *p = probeResult;
    Char name[24];

    if (!TblGetSelection(table, &r, &c))
        r = c = -1;
    p = probeNumber(p, r);
    *p++ = ' ';
    p = probeNumber(p, c);
    for (r = 0; r < TblGetNumberOfRows(table) && r < 7; r++) {
        *p++ = ' ';
        p = probeNumber(p, TblRowUsable(table, r));
        *p++ = ' ';
        p = probeNumber(p, TblRowInvalid(table, r));
        *p++ = ' ';
        p = probeNumber(p, TblGetRowHeight(table, r));
    }
    *p = 0;
    StrPrintF(name, "%d %s", step++, what);
    probe("table", name, probeResult);
    TblGetItemBounds(table, 1, 1, &b);
    p = probeNumber(probeResult, b.topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, b.topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, b.extent.x);
    *p++ = ' ';
    probeNumber(p, b.extent.y);
    probe("bounds", name, probeResult);
    picture(name);
}

static void shown(UInt16 many, Coord spacing)
{
    UInt16 c;

    columns = many;
    for (c = 0; c < many; c++) {
        TblSetColumnUsable(table, c, true);
        TblSetColumnSpacing(table, c, spacing);
        TblSetCustomDrawProcedure(table, c, drawn);
        TblSetLoadDataProcedure(table, c, load);
    }
    FrmDrawForm(form);
    state("made");
}

static void change(const Char *what, Int16 r, Int16 c, Int16 arg)
{
    switch (what[0]) {
    case 's':
        if (what[1] == 'e')
            TblSelectItem(table, r, c);
        else
            TblSetColumnSpacing(table, c, arg);
        break;
    case 'u':
        if (what[1] == 'n')
            TblUnhighlightSelection(table);
        else
            TblSetRowUsable(table, r, arg & 1);
        break;
    case 'i':
        if (what[2] == 'v')
            TblMarkRowInvalid(table, r);
        else if (what[2] == 's')
            TblInsertRow(table, r);
        else
            TblSetItemInt(table, r, c, 0);
        break;
    case 'r':
        if (what[2] == 'd')
            TblRedrawTable(table);
        else
            TblRemoveRow(table, r);
        break;
    case 'h':
        TblSetRowHeight(table, r, 11 + arg);
        break;
    case 'c':
        TblSetColumnUsable(table, c, arg & 1);
        break;
    case 'd':
        TblDrawTable(table);
        break;
    case 'e':
        TblEraseTable(table);
        break;
    case 'm':
        TblMarkTableInvalid(table);
        break;
    }
    state(what);
}

static void leave(void)
{
    FrmEraseForm(form);
    FrmDeleteForm(form);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    begin(2000);
    item(0, 0, narrowTextTableItem, 0, 1);
    item(1, 0, dateTableItem, -1, 0);
    item(2, 0, checkboxTableItem, 0, 2);
    item(0, 1, popupTriggerTableItem, 2, 2);
    item(1, 1, labelTableItem, 0, 2);
    item(2, 1, labelTableItem, 2, 0);
    row(0, 15, 1, 1);
    row(1, 11, 1, 1);
    row(2, 15, 1, 1);
    shown(2, 2);
    change("draw", 2, 1, 1);
    change("unhighlight", 2, 0, 0);
    change("erase", 0, 0, 13);
    change("insert", 1, 1, 13);
    change("mask", 1, 0, 13);
    change("erase", 2, 0, 1);
    leave();
    begin(2100);
    item(0, 0, popupTriggerTableItem, 2, 0);
    item(1, 0, popupTriggerTableItem, 2, 0);
    item(2, 0, popupTriggerTableItem, 1, 0);
    item(0, 1, labelTableItem, 3, 2);
    item(1, 1, labelTableItem, 4, 0);
    item(2, 1, popupTriggerTableItem, 2, 2);
    item(0, 2, narrowTextTableItem, 9, 2);
    item(1, 2, textWithNoteTableItem, 2, 0);
    item(2, 2, textWithNoteTableItem, 3, 0);
    row(0, 20, 1, 1);
    row(1, 12, 1, 1);
    row(2, 15, 1, 1);
    shown(3, 3);
    change("redraw", 2, 1, 0);
    change("usable", 2, 1, 7);
    change("select", 0, 0, 7);
    change("erase", 2, 0, 7);
    change("height", 0, 1, 0);
    change("item", 1, 2, 7);
    leave();
    begin(2200);
    item(0, 0, dateTableItem, 48977, 1);
    item(1, 0, dateTableItem, -1, 2);
    item(2, 0, dateTableItem, 48724, 0);
    item(3, 0, numericTableItem, 0, 0);
    item(4, 0, dateTableItem, 46216, 0);
    item(5, 0, dateTableItem, 49402, 1);
    item(0, 1, customTableItem, 3, 2);
    item(1, 1, customTableItem, 4, 2);
    item(2, 1, labelTableItem, 0, 2);
    item(3, 1, customTableItem, 4, 1);
    item(4, 1, customTableItem, 2, 0);
    item(5, 1, checkboxTableItem, 0, 0);
    item(0, 2, dateTableItem, 47227, 1);
    item(1, 2, textWithNoteTableItem, 4, 0);
    item(2, 2, textWithNoteTableItem, 3, 2);
    item(3, 2, textWithNoteTableItem, 0, 2);
    item(4, 2, checkboxTableItem, 0, 2);
    item(5, 2, textWithNoteTableItem, 3, 0);
    item(0, 3, dateTableItem, 48014, 0);
    item(1, 3, dateTableItem, -1, 1);
    item(2, 3, dateTableItem, 46676, 0);
    item(3, 3, checkboxTableItem, 1, 0);
    item(4, 3, dateTableItem, 48484, 0);
    item(5, 3, dateTableItem, -1, 2);
    row(0, 11, 1, 1);
    row(1, 15, 0, 1);
    row(2, 12, 1, 1);
    row(3, 11, 0, 1);
    row(4, 20, 1, 1);
    row(5, 20, 1, 1);
    shown(4, 1);
    change("redraw", 1, 1, 7);
    change("redraw", 4, 2, 13);
    change("erase", 1, 2, 13);
    change("height", 0, 1, 13);
    change("invalid", 2, 0, 0);
    change("select", 4, 0, 7);
    leave();
    begin(2300);
    item(0, 0, narrowTextTableItem, 8, 1);
    item(1, 0, narrowTextTableItem, 0, 0);
    item(2, 0, textTableItem, 1, 1);
    item(3, 0, narrowTextTableItem, 3, 0);
    item(0, 1, dateTableItem, -1, 2);
    item(1, 1, textWithNoteTableItem, 4, 0);
    item(2, 1, popupTriggerTableItem, 1, 0);
    item(3, 1, popupTriggerTableItem, 1, 0);
    item(0, 2, textTableItem, 1, 2);
    item(1, 2, textWithNoteTableItem, 4, 0);
    item(2, 2, checkboxTableItem, 1, 2);
    item(3, 2, textWithNoteTableItem, 3, 1);
    item(0, 3, dateTableItem, 48022, 1);
    item(1, 3, labelTableItem, 3, 2);
    item(2, 3, labelTableItem, 1, 2);
    item(3, 3, labelTableItem, 3, 0);
    row(0, 15, 1, 1);
    row(1, 20, 1, 1);
    row(2, 11, 1, 1);
    row(3, 15, 1, 1);
    shown(4, 4);
    change("redraw", 1, 3, 1);
    change("mask", 1, 0, 0);
    change("height", 1, 0, 13);
    change("redraw", 1, 0, 13);
    change("spacing", 2, 0, 0);
    change("insert", 0, 1, 0);
    leave();
    begin(2400);
    item(0, 0, dateTableItem, 49365, 0);
    item(1, 0, labelTableItem, 4, 0);
    item(2, 0, textWithNoteTableItem, 1, 0);
    item(0, 1, checkboxTableItem, 0, 0);
    item(1, 1, dateTableItem, -1, 1);
    item(2, 1, customTableItem, 2, 2);
    item(0, 2, labelTableItem, 3, 2);
    item(1, 2, customTableItem, 4, 1);
    item(2, 2, customTableItem, 2, 2);
    row(0, 12, 1, 1);
    row(1, 20, 1, 1);
    row(2, 11, 1, 1);
    shown(3, 2);
    change("column", 0, 1, 7);
    change("remove", 1, 1, 13);
    change("item", 0, 2, 0);
    change("unhighlight", 0, 2, 13);
    change("column", 1, 0, 7);
    change("usable", 2, 1, 13);
    leave();
    begin(2500);
    item(0, 0, dateTableItem, 47174, 1);
    item(1, 0, dateTableItem, -1, 2);
    item(2, 0, dateTableItem, 50074, 0);
    item(3, 0, dateTableItem, -1, 2);
    item(4, 0, dateTableItem, 46836, 0);
    item(5, 0, narrowTextTableItem, 9, 1);
    item(0, 1, textWithNoteTableItem, 1, 0);
    item(1, 1, textWithNoteTableItem, 2, 0);
    item(2, 1, customTableItem, 3, 1);
    item(3, 1, textWithNoteTableItem, 2, 1);
    item(4, 1, timeTableItem, 2, 2);
    item(5, 1, textWithNoteTableItem, 0, 0);
    item(0, 2, dateTableItem, -1, 2);
    item(1, 2, dateTableItem, -1, 1);
    item(2, 2, dateTableItem, -1, 2);
    item(3, 2, checkboxTableItem, 0, 2);
    item(4, 2, dateTableItem, -1, 1);
    item(5, 2, narrowTextTableItem, 5, 0);
    row(0, 20, 1, 1);
    row(1, 11, 1, 1);
    row(2, 11, 1, 1);
    row(3, 11, 1, 1);
    row(4, 11, 1, 1);
    row(5, 11, 0, 1);
    shown(3, 3);
    change("draw", 2, 1, 13);
    change("invalid", 3, 1, 13);
    change("invalid", 2, 0, 1);
    change("draw", 4, 2, 13);
    change("insert", 1, 0, 7);
    change("insert", 5, 0, 1);
    leave();
    begin(2600);
    item(0, 0, dateTableItem, -1, 1);
    item(1, 0, dateTableItem, -1, 1);
    item(2, 0, dateTableItem, 46155, 0);
    item(3, 0, dateTableItem, -1, 0);
    item(4, 0, dateTableItem, -1, 0);
    item(5, 0, dateTableItem, -1, 2);
    item(0, 1, timeTableItem, 4, 0);
    item(1, 1, timeTableItem, 4, 1);
    item(2, 1, timeTableItem, 4, 0);
    item(3, 1, textTableItem, 2, 1);
    item(4, 1, dateTableItem, -1, 0);
    item(5, 1, timeTableItem, 4, 2);
    item(0, 2, popupTriggerTableItem, 2, 0);
    item(1, 2, timeTableItem, 4, 0);
    item(2, 2, labelTableItem, 2, 1);
    item(3, 2, checkboxTableItem, 1, 0);
    item(4, 2, labelTableItem, 4, 0);
    item(5, 2, labelTableItem, 0, 0);
    row(0, 12, 0, 1);
    row(1, 11, 1, 1);
    row(2, 15, 1, 1);
    row(3, 11, 1, 1);
    row(4, 11, 1, 0);
    row(5, 11, 1, 1);
    shown(3, 0);
    change("erase", 0, 2, 0);
    change("unhighlight", 3, 1, 7);
    change("mask", 1, 0, 0);
    change("redraw", 0, 1, 13);
    change("erase", 5, 2, 1);
    change("insert", 5, 1, 0);
    leave();
    begin(2700);
    item(0, 0, dateTableItem, -1, 0);
    item(1, 0, timeTableItem, 0, 2);
    item(2, 0, textWithNoteTableItem, 3, 1);
    item(3, 0, dateTableItem, 48949, 2);
    item(0, 1, textTableItem, 0, 1);
    item(1, 1, popupTriggerTableItem, 1, 0);
    item(2, 1, popupTriggerTableItem, 2, 2);
    item(3, 1, dateTableItem, -1, 0);
    item(0, 2, popupTriggerTableItem, 2, 0);
    item(1, 2, dateTableItem, 47992, 1);
    item(2, 2, numericTableItem, 7, 1);
    item(3, 2, timeTableItem, 1, 0);
    item(0, 3, narrowTextTableItem, 3, 0);
    item(1, 3, timeTableItem, 3, 0);
    item(2, 3, customTableItem, 0, 0);
    item(3, 3, customTableItem, 2, 0);
    row(0, 11, 1, 1);
    row(1, 15, 1, 1);
    row(2, 11, 1, 1);
    row(3, 20, 1, 1);
    shown(4, 1);
    change("usable", 0, 2, 0);
    change("remove", 0, 1, 1);
    change("item", 2, 3, 0);
    change("column", 0, 3, 0);
    change("height", 2, 3, 7);
    change("mask", 2, 3, 0);
    leave();

    probeEnd();
    return 0;
}
