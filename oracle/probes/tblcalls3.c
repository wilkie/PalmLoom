/*
 * A table of five rows, of a check box, a number, a label, a text and a
 * column its program draws, given 50 calls in a pseudo-random order, seed
 * 3: each call, and after it the table's selection, whether it is
 * edited, each row's usable, selectable and invalid marks and height, and
 * the bounds of one item; and the screen by hash (picture.h). The debug
 * ROM stops at a text item drawn in a row one high.
 */

#include "probe.h"
#include "picture.h"

static UInt32 seed = 3UL;
static FormType *form;
static TableType *table;
static MemHandle texts[5];
static UInt16 loads, saves, draws;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static Err load(void *of, Int16 row, Int16 column, Boolean editing,
    MemHandle *handle, Int16 *offset, Int16 *size, FieldType *field)
{
    loads++;
    *handle = texts[row];
    *offset = 0;
    *size = MemHandleSize(texts[row]);
    return errNone;
}

static Boolean save(void *of, Int16 row, Int16 column)
{
    saves++;
    return false;
}

static void custom(void *of, Int16 row, Int16 column, RectangleType *bounds)
{
    draws++;
    WinDrawLine(bounds->topLeft.x, bounds->topLeft.y,
        bounds->topLeft.x + bounds->extent.x - 1, bounds->topLeft.y + bounds->extent.y - 1);
}

static void setUp(void)
{
    static const Char *const labels[] = { "One", "Two two", "", "Four", "Five is long" };
    static const Char *const starts[] = { "Words", "a", "", "Some more words here", "two\nlines" };
    UInt16 row, column;

    for (row = 0; row < 5; row++) {
        texts[row] = MemHandleNew(StrLen(starts[row]) + 1);
        StrCopy(MemHandleLock(texts[row]), starts[row]);
        MemHandleUnlock(texts[row]);
        TblSetItemStyle(table, row, 0, checkboxTableItem);
        TblSetItemStyle(table, row, 1, numericTableItem);
        TblSetItemStyle(table, row, 2, labelTableItem);
        TblSetItemStyle(table, row, 3, textTableItem);
        TblSetItemStyle(table, row, 4, customTableItem);
        TblSetItemInt(table, row, 0, row & 1);
        TblSetItemInt(table, row, 1, row * 7 + 3);
        TblSetItemPtr(table, row, 2, (void *)labels[row]);
        TblSetRowID(table, row, row + 10);
        TblSetRowData(table, row, row + 20);
    }
    for (column = 0; column < 5; column++)
        TblSetColumnUsable(table, column, true);
    TblSetLoadDataProcedure(table, 3, load);
    TblSetSaveDataProcedure(table, 3, save);
    TblSetCustomDrawProcedure(table, 4, custom);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 step, row, column, i, value;
    Int16 r, c;
    RectangleType box;
    Char args[60], *p;
    const Char *name;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(4010);
    table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4011));
    setUp();
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    for (step = 0; step < 50; step++) {
        row = any(5);
        column = any(5);
        value = any(30);
        p = next(args, step);
        p = next(p, row);
        p = next(p, column);
        next(p, value);
        loads = saves = draws = 0;
        switch (any(24)) {
        case 0:
            name = "TblDrawTable";
            TblDrawTable(table);
            break;
        case 1: case 2: case 3:
            name = "TblRedrawTable";
            TblRedrawTable(table);
            break;
        case 4:
            name = "TblEraseTable";
            TblEraseTable(table);
            break;
        case 5: case 6: case 7:
            name = "TblSelectItem";
            TblSelectItem(table, row, column);
            break;
        case 8:
            name = "TblUnhighlightSelection";
            TblUnhighlightSelection(table);
            break;
        case 9:
            name = "TblSetRowUsable";
            TblSetRowUsable(table, row, value & 1);
            break;
        case 10:
            name = "TblSetColumnUsable";
            TblSetColumnUsable(table, column, value % 3 != 0);
            break;
        case 11:
            name = "TblSetRowSelectable";
            TblSetRowSelectable(table, row, value & 1);
            break;
        case 12:
            name = "TblSetRowHeight";
            TblSetRowHeight(table, row, value + 1);
            break;
        case 13:
            name = "TblSetColumnWidth";
            TblSetColumnWidth(table, column, value + 5);
            break;
        case 14:
            name = "TblSetColumnSpacing";
            TblSetColumnSpacing(table, column, value % 6);
            break;
        case 15:
            name = "TblMarkRowInvalid";
            TblMarkRowInvalid(table, row);
            break;
        case 16:
            name = "TblMarkTableInvalid";
            TblMarkTableInvalid(table);
            break;
        case 17:
            name = "TblInsertRow";
            if (TblGetSelection(table, &r, &c) || TblEditing(table)) {
                TblGetSelection(table, &r, &c);
                if (r == 4) {
                    name = "no TblInsertRow";
                    break;
                }
            }
            TblInsertRow(table, row);
            break;
        case 18:
            name = "TblRemoveRow";
            TblRemoveRow(table, row);
            break;
        case 19:
            name = "TblReleaseFocus";
            TblReleaseFocus(table);
            break;
        case 20:
            name = "TblGrabFocus";
            if (!TblEditing(table) && TblRowUsable(table, row))
                TblGrabFocus(table, row, 3);
            else
                name = "no TblGrabFocus";
            break;
        case 21:
            name = "TblSetItemInt";
            TblSetItemInt(table, row, column & 1, value);
            break;
        case 22:
            name = "TblSetItemFont";
            TblSetItemFont(table, row, column, value % 3);
            break;
        default:
            name = "TblSetRowStaticHeight";
            TblSetRowStaticHeight(table, row, value & 1);
        }
        p = probeResult;
        if (TblGetSelection(table, &r, &c)) {
            p = next(p, r);
            p = next(p, c);
        }
        *p++ = TblEditing(table) ? 'E' : '-';
        *p++ = ' ';
        for (i = 0; i < 5; i++) {
            *p++ = TblRowUsable(table, i) ? 'u' : '-';
            *p++ = TblRowSelectable(table, i) ? 's' : '-';
            *p++ = TblRowInvalid(table, i) ? 'i' : '-';
            p = next(p, TblGetRowHeight(table, i));
        }
        p = next(p, TblGetLastUsableRow(table));
        p = next(p, TblGetRowID(table, row));
        TblGetItemBounds(table, row, column, &box);
        p = next(p, box.topLeft.x);
        p = next(p, box.topLeft.y);
        p = next(p, box.extent.x);
        p = next(p, box.extent.y);
        p = next(p, loads);
        p = next(p, saves);
        next(p, draws);
        probe(name, args, probeResult);
        picture(args);
    }
    probeEnd();
    return 0;
}
