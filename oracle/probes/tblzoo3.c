/*
 * 8 tables, their columns, rows, and each item's style, value and font
 * made in a pseudo-random order, seed 3: each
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
    item(1, 0, timeTableItem, 0, 0);
    item(2, 0, timeTableItem, 3, 2);
    item(3, 0, timeTableItem, 2, 2);
    item(0, 1, popupTriggerTableItem, 0, 1);
    item(1, 1, narrowTextTableItem, 3, 1);
    item(2, 1, narrowTextTableItem, 6, 0);
    item(3, 1, narrowTextTableItem, 9, 1);
    row(0, 20, 1, 1);
    row(1, 11, 1, 1);
    row(2, 11, 0, 0);
    row(3, 12, 1, 1);
    shown(2, 0);
    change("item", 2, 1, 7);
    change("unhighlight", 3, 1, 13);
    change("item", 3, 0, 7);
    change("height", 1, 1, 13);
    change("redraw", 2, 1, 0);
    change("erase", 3, 1, 0);
    leave();
    begin(2100);
    item(0, 0, timeTableItem, 2, 2);
    item(1, 0, narrowTextTableItem, 4, 2);
    item(2, 0, narrowTextTableItem, 3, 0);
    item(3, 0, narrowTextTableItem, 7, 0);
    item(0, 1, dateTableItem, -1, 0);
    item(1, 1, numericTableItem, 42, 1);
    item(2, 1, labelTableItem, 4, 2);
    item(3, 1, numericTableItem, 12345, 1);
    item(0, 2, checkboxTableItem, 0, 0);
    item(1, 2, customTableItem, 2, 0);
    item(2, 2, customTableItem, 1, 0);
    item(3, 2, dateTableItem, 50035, 2);
    row(0, 11, 1, 1);
    row(1, 11, 1, 1);
    row(2, 11, 1, 1);
    row(3, 11, 1, 1);
    shown(3, 4);
    change("remove", 2, 0, 7);
    change("select", 2, 1, 13);
    change("column", 2, 1, 7);
    change("invalid", 2, 1, 0);
    change("unhighlight", 0, 2, 13);
    change("erase", 0, 2, 1);
    leave();
    begin(2200);
    item(0, 0, timeTableItem, 3, 2);
    item(1, 0, narrowTextTableItem, 6, 0);
    item(2, 0, numericTableItem, -5, 0);
    item(3, 0, timeTableItem, 0, 0);
    item(4, 0, popupTriggerTableItem, 0, 1);
    item(0, 1, timeTableItem, 0, 0);
    item(1, 1, timeTableItem, 3, 1);
    item(2, 1, timeTableItem, 3, 0);
    item(3, 1, timeTableItem, 3, 2);
    item(4, 1, timeTableItem, 2, 0);
    row(0, 20, 0, 1);
    row(1, 15, 1, 1);
    row(2, 12, 1, 1);
    row(3, 12, 1, 1);
    row(4, 11, 1, 1);
    shown(2, 3);
    change("erase", 1, 1, 13);
    change("draw", 4, 0, 13);
    change("column", 4, 0, 13);
    change("draw", 0, 1, 0);
    change("remove", 1, 0, 0);
    change("invalid", 2, 0, 1);
    leave();
    begin(2300);
    item(0, 0, numericTableItem, 0, 0);
    item(1, 0, dateTableItem, 46123, 0);
    item(2, 0, textTableItem, 3, 0);
    item(3, 0, dateTableItem, 46903, 1);
    item(0, 1, numericTableItem, -5, 0);
    item(1, 1, narrowTextTableItem, 8, 1);
    item(2, 1, narrowTextTableItem, 2, 0);
    item(3, 1, textWithNoteTableItem, 0, 2);
    item(0, 2, textWithNoteTableItem, 1, 1);
    item(1, 2, textWithNoteTableItem, 3, 0);
    item(2, 2, textWithNoteTableItem, 2, 1);
    item(3, 2, checkboxTableItem, 1, 2);
    row(0, 11, 1, 1);
    row(1, 11, 1, 1);
    row(2, 11, 1, 1);
    row(3, 15, 1, 1);
    shown(3, 1);
    change("select", 3, 0, 7);
    change("spacing", 1, 0, 13);
    change("erase", 0, 2, 0);
    change("select", 2, 2, 1);
    change("insert", 0, 1, 0);
    change("mask", 2, 1, 7);
    leave();
    begin(2400);
    item(0, 0, dateTableItem, -1, 0);
    item(1, 0, dateTableItem, 46908, 0);
    item(2, 0, dateTableItem, -1, 2);
    item(3, 0, dateTableItem, -1, 0);
    item(0, 1, dateTableItem, -1, 2);
    item(1, 1, dateTableItem, 46319, 0);
    item(2, 1, dateTableItem, -1, 0);
    item(3, 1, dateTableItem, -1, 1);
    item(0, 2, textTableItem, 3, 0);
    item(1, 2, textTableItem, 0, 2);
    item(2, 2, textTableItem, 3, 1);
    item(3, 2, narrowTextTableItem, 6, 1);
    row(0, 20, 1, 0);
    row(1, 11, 1, 0);
    row(2, 15, 1, 1);
    row(3, 11, 1, 1);
    shown(3, 1);
    change("remove", 3, 1, 7);
    change("item", 1, 2, 13);
    change("remove", 0, 0, 1);
    change("draw", 0, 1, 0);
    change("erase", 0, 1, 1);
    change("column", 0, 2, 0);
    leave();
    begin(2500);
    item(0, 0, customTableItem, 0, 0);
    item(1, 0, dateTableItem, -1, 1);
    item(2, 0, textWithNoteTableItem, 0, 0);
    item(3, 0, popupTriggerTableItem, 2, 2);
    item(4, 0, numericTableItem, 999, 0);
    item(5, 0, popupTriggerTableItem, 2, 2);
    item(0, 1, narrowTextTableItem, 6, 0);
    item(1, 1, narrowTextTableItem, 7, 2);
    item(2, 1, narrowTextTableItem, 0, 0);
    item(3, 1, narrowTextTableItem, 0, 0);
    item(4, 1, narrowTextTableItem, 11, 1);
    item(5, 1, narrowTextTableItem, 7, 2);
    item(0, 2, narrowTextTableItem, 3, 1);
    item(1, 2, narrowTextTableItem, 8, 0);
    item(2, 2, narrowTextTableItem, 5, 0);
    item(3, 2, narrowTextTableItem, 8, 2);
    item(4, 2, narrowTextTableItem, 0, 0);
    item(5, 2, narrowTextTableItem, 8, 1);
    row(0, 11, 1, 1);
    row(1, 11, 1, 0);
    row(2, 15, 1, 1);
    row(3, 20, 1, 1);
    row(4, 11, 1, 1);
    row(5, 11, 0, 1);
    shown(3, 3);
    change("erase", 2, 1, 13);
    change("redraw", 2, 1, 7);
    change("insert", 1, 2, 7);
    change("unhighlight", 4, 0, 13);
    change("remove", 1, 1, 7);
    change("select", 2, 2, 0);
    leave();
    begin(2600);
    item(0, 0, numericTableItem, 7, 1);
    item(1, 0, numericTableItem, 12345, 2);
    item(2, 0, numericTableItem, -5, 0);
    item(3, 0, customTableItem, 0, 0);
    item(0, 1, dateTableItem, -1, 0);
    item(1, 1, dateTableItem, 47462, 0);
    item(2, 1, dateTableItem, -1, 1);
    item(3, 1, dateTableItem, 47269, 0);
    item(0, 2, textTableItem, 3, 0);
    item(1, 2, textWithNoteTableItem, 3, 2);
    item(2, 2, numericTableItem, 42, 0);
    item(3, 2, checkboxTableItem, 1, 1);
    row(0, 20, 1, 1);
    row(1, 15, 1, 1);
    row(2, 11, 1, 1);
    row(3, 15, 1, 1);
    shown(3, 2);
    change("column", 2, 2, 7);
    change("item", 2, 1, 7);
    change("redraw", 1, 0, 1);
    change("draw", 2, 2, 1);
    change("redraw", 3, 1, 13);
    change("unhighlight", 3, 1, 1);
    leave();
    begin(2700);
    item(0, 0, checkboxTableItem, 1, 2);
    item(1, 0, popupTriggerTableItem, 1, 1);
    item(2, 0, narrowTextTableItem, 1, 0);
    item(3, 0, checkboxTableItem, 0, 1);
    item(4, 0, checkboxTableItem, 1, 0);
    item(5, 0, labelTableItem, 3, 0);
    item(0, 1, dateTableItem, -1, 1);
    item(1, 1, textTableItem, 3, 2);
    item(2, 1, customTableItem, 0, 0);
    item(3, 1, checkboxTableItem, 0, 2);
    item(4, 1, textWithNoteTableItem, 4, 1);
    item(5, 1, numericTableItem, 42, 0);
    item(0, 2, textTableItem, 1, 2);
    item(1, 2, narrowTextTableItem, 4, 1);
    item(2, 2, dateTableItem, 46728, 0);
    item(3, 2, dateTableItem, -1, 2);
    item(4, 2, dateTableItem, -1, 0);
    item(5, 2, dateTableItem, 49805, 0);
    item(0, 3, numericTableItem, 42, 0);
    item(1, 3, textTableItem, 0, 1);
    item(2, 3, customTableItem, 4, 1);
    item(3, 3, customTableItem, 0, 1);
    item(4, 3, customTableItem, 4, 1);
    item(5, 3, customTableItem, 0, 0);
    row(0, 20, 1, 0);
    row(1, 20, 1, 1);
    row(2, 11, 1, 1);
    row(3, 11, 0, 1);
    row(4, 11, 1, 1);
    row(5, 12, 1, 1);
    shown(4, 2);
    change("column", 4, 1, 1);
    change("invalid", 2, 2, 7);
    change("mask", 0, 0, 1);
    change("erase", 0, 1, 13);
    change("usable", 0, 2, 1);
    change("unhighlight", 0, 3, 7);
    leave();

    probeEnd();
    return 0;
}
