/*
 * 8 tables, their columns, rows, and each item's style, value and font
 * made in a pseudo-random order, seed 2: each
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
    item(0, 0, timeTableItem, 4, 2);
    item(1, 0, timeTableItem, 1, 0);
    item(2, 0, timeTableItem, 4, 0);
    item(0, 1, textWithNoteTableItem, 3, 0);
    item(1, 1, textTableItem, 4, 2);
    item(2, 1, textTableItem, 2, 1);
    row(0, 20, 1, 1);
    row(1, 20, 1, 1);
    row(2, 11, 1, 1);
    shown(2, 4);
    change("mask", 0, 1, 0);
    change("mask", 0, 0, 0);
    change("column", 2, 0, 7);
    change("column", 0, 0, 1);
    change("item", 1, 0, 1);
    change("mask", 0, 1, 0);
    leave();
    begin(2100);
    item(0, 0, checkboxTableItem, 0, 0);
    item(1, 0, customTableItem, 0, 1);
    item(2, 0, customTableItem, 1, 2);
    item(3, 0, customTableItem, 3, 1);
    item(4, 0, customTableItem, 4, 0);
    item(0, 1, narrowTextTableItem, 3, 0);
    item(1, 1, dateTableItem, -1, 1);
    item(2, 1, labelTableItem, 0, 0);
    item(3, 1, narrowTextTableItem, 10, 2);
    item(4, 1, narrowTextTableItem, 6, 0);
    row(0, 20, 1, 0);
    row(1, 20, 1, 0);
    row(2, 15, 1, 1);
    row(3, 11, 1, 1);
    row(4, 12, 1, 0);
    shown(2, 3);
    change("select", 0, 1, 1);
    change("item", 0, 1, 0);
    change("height", 3, 1, 1);
    change("mask", 4, 0, 0);
    change("redraw", 0, 1, 7);
    change("mask", 0, 0, 13);
    leave();
    begin(2200);
    item(0, 0, numericTableItem, 12345, 0);
    item(1, 0, checkboxTableItem, 1, 1);
    item(2, 0, numericTableItem, 999, 1);
    item(0, 1, textWithNoteTableItem, 0, 0);
    item(1, 1, narrowTextTableItem, 10, 2);
    item(2, 1, textWithNoteTableItem, 1, 1);
    row(0, 11, 1, 1);
    row(1, 11, 1, 0);
    row(2, 20, 1, 1);
    shown(2, 0);
    change("erase", 2, 1, 1);
    change("height", 2, 0, 13);
    change("redraw", 1, 1, 13);
    change("draw", 2, 1, 7);
    change("insert", 1, 0, 1);
    change("insert", 2, 0, 13);
    leave();
    begin(2300);
    item(0, 0, customTableItem, 4, 0);
    item(1, 0, customTableItem, 4, 0);
    item(2, 0, customTableItem, 0, 2);
    item(3, 0, numericTableItem, 0, 2);
    item(4, 0, customTableItem, 1, 0);
    item(5, 0, customTableItem, 2, 2);
    item(0, 1, narrowTextTableItem, 10, 2);
    item(1, 1, narrowTextTableItem, 1, 0);
    item(2, 1, narrowTextTableItem, 10, 1);
    item(3, 1, narrowTextTableItem, 7, 2);
    item(4, 1, textTableItem, 2, 0);
    item(5, 1, narrowTextTableItem, 5, 1);
    item(0, 2, narrowTextTableItem, 4, 2);
    item(1, 2, popupTriggerTableItem, 1, 0);
    item(2, 2, narrowTextTableItem, 8, 2);
    item(3, 2, dateTableItem, -1, 0);
    item(4, 2, popupTriggerTableItem, 0, 0);
    item(5, 2, popupTriggerTableItem, 1, 1);
    item(0, 3, textWithNoteTableItem, 3, 2);
    item(1, 3, numericTableItem, 7, 2);
    item(2, 3, textWithNoteTableItem, 0, 2);
    item(3, 3, textWithNoteTableItem, 1, 2);
    item(4, 3, customTableItem, 1, 0);
    item(5, 3, textWithNoteTableItem, 4, 0);
    row(0, 11, 1, 1);
    row(1, 20, 1, 1);
    row(2, 11, 1, 1);
    row(3, 15, 1, 1);
    row(4, 15, 0, 1);
    row(5, 20, 1, 1);
    shown(4, 4);
    change("select", 1, 1, 1);
    change("height", 1, 2, 7);
    change("height", 1, 3, 1);
    change("height", 2, 2, 0);
    change("insert", 0, 3, 7);
    change("redraw", 4, 3, 7);
    leave();
    begin(2400);
    item(0, 0, dateTableItem, -1, 1);
    item(1, 0, textTableItem, 0, 0);
    item(2, 0, textWithNoteTableItem, 1, 1);
    item(3, 0, labelTableItem, 0, 1);
    item(4, 0, checkboxTableItem, 0, 2);
    item(5, 0, dateTableItem, 49869, 2);
    item(0, 1, textTableItem, 3, 0);
    item(1, 1, narrowTextTableItem, 0, 1);
    item(2, 1, textTableItem, 2, 0);
    item(3, 1, textTableItem, 3, 2);
    item(4, 1, dateTableItem, 48263, 2);
    item(5, 1, textTableItem, 3, 2);
    row(0, 11, 0, 1);
    row(1, 15, 0, 1);
    row(2, 11, 1, 1);
    row(3, 11, 1, 1);
    row(4, 11, 1, 1);
    row(5, 15, 1, 1);
    shown(2, 2);
    change("insert", 2, 1, 0);
    change("draw", 3, 0, 7);
    change("select", 0, 1, 0);
    change("unhighlight", 5, 0, 1);
    change("usable", 1, 0, 1);
    change("spacing", 2, 0, 0);
    leave();
    begin(2500);
    item(0, 0, textTableItem, 2, 1);
    item(1, 0, labelTableItem, 4, 0);
    item(2, 0, customTableItem, 0, 1);
    item(3, 0, labelTableItem, 0, 0);
    item(0, 1, dateTableItem, 46647, 0);
    item(1, 1, dateTableItem, 49253, 0);
    item(2, 1, timeTableItem, 1, 1);
    item(3, 1, dateTableItem, 47221, 2);
    item(0, 2, textTableItem, 3, 1);
    item(1, 2, checkboxTableItem, 1, 2);
    item(2, 2, dateTableItem, 49849, 2);
    item(3, 2, textTableItem, 2, 1);
    item(0, 3, dateTableItem, -1, 2);
    item(1, 3, dateTableItem, 48993, 0);
    item(2, 3, dateTableItem, 48971, 2);
    item(3, 3, dateTableItem, -1, 0);
    row(0, 11, 1, 1);
    row(1, 20, 0, 0);
    row(2, 20, 1, 1);
    row(3, 12, 1, 1);
    shown(4, 3);
    change("column", 3, 3, 7);
    change("select", 1, 2, 1);
    change("usable", 2, 1, 1);
    change("insert", 1, 1, 13);
    change("invalid", 3, 2, 1);
    change("insert", 1, 0, 13);
    leave();
    begin(2600);
    item(0, 0, dateTableItem, -1, 1);
    item(1, 0, textTableItem, 3, 2);
    item(2, 0, textTableItem, 1, 2);
    item(3, 0, textTableItem, 1, 1);
    item(4, 0, textTableItem, 4, 1);
    item(0, 1, narrowTextTableItem, 1, 0);
    item(1, 1, narrowTextTableItem, 3, 0);
    item(2, 1, numericTableItem, 7, 1);
    item(3, 1, narrowTextTableItem, 0, 0);
    item(4, 1, narrowTextTableItem, 9, 1);
    item(0, 2, narrowTextTableItem, 7, 1);
    item(1, 2, textWithNoteTableItem, 1, 1);
    item(2, 2, customTableItem, 4, 0);
    item(3, 2, customTableItem, 0, 2);
    item(4, 2, customTableItem, 0, 0);
    row(0, 11, 0, 0);
    row(1, 11, 1, 0);
    row(2, 12, 1, 1);
    row(3, 11, 1, 1);
    row(4, 11, 1, 1);
    shown(3, 3);
    change("item", 2, 0, 1);
    change("redraw", 2, 1, 1);
    change("insert", 2, 1, 13);
    change("remove", 3, 1, 7);
    change("height", 1, 2, 13);
    change("redraw", 4, 1, 13);
    leave();
    begin(2700);
    item(0, 0, textWithNoteTableItem, 1, 2);
    item(1, 0, textTableItem, 4, 0);
    item(2, 0, narrowTextTableItem, 6, 1);
    item(3, 0, textTableItem, 2, 1);
    item(4, 0, dateTableItem, -1, 1);
    item(0, 1, narrowTextTableItem, 5, 2);
    item(1, 1, labelTableItem, 1, 2);
    item(2, 1, textTableItem, 3, 0);
    item(3, 1, timeTableItem, 4, 2);
    item(4, 1, labelTableItem, 4, 0);
    item(0, 2, dateTableItem, -1, 0);
    item(1, 2, dateTableItem, 47732, 0);
    item(2, 2, dateTableItem, -1, 0);
    item(3, 2, timeTableItem, 1, 0);
    item(4, 2, numericTableItem, 42, 1);
    item(0, 3, narrowTextTableItem, 2, 1);
    item(1, 3, narrowTextTableItem, 10, 0);
    item(2, 3, narrowTextTableItem, 2, 0);
    item(3, 3, narrowTextTableItem, 6, 0);
    item(4, 3, narrowTextTableItem, 3, 0);
    row(0, 15, 0, 1);
    row(1, 11, 1, 1);
    row(2, 11, 1, 1);
    row(3, 20, 0, 1);
    row(4, 20, 0, 1);
    shown(4, 0);
    change("unhighlight", 0, 1, 1);
    change("select", 2, 2, 0);
    change("erase", 1, 2, 1);
    change("draw", 4, 0, 1);
    change("spacing", 0, 0, 0);
    change("mask", 3, 3, 0);
    leave();

    probeEnd();
    return 0;
}
