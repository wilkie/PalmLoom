/*
 * A program as the Date Book's day view, made in a pseudo-random order,
 * seed 1: a table of 6 rows, each a time, a bar the program draws and a
 * text edited in place, push buttons for the days. 46 steps of an event
 * loop, each a tap, a drag, keys, a row put in, taken out, marked or moved
 * to. After each the events that came, what is selected and edited, the
 * rows' IDs, data and heights, and the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

#define ROWS 6
#define RECORDS 24
#define WIDE 115
#define FONT 0

static FormType *form;
static TableType *table;
static MemHandle texts[RECORDS];
static UInt16 order[RECORDS];
static Int16 top, count;
static UInt16 step, drawn, made;
static Char seen[220];
static Char *end = seen;

static const Char *const words[] = { "", "gypsy quay", "A longer text than fits on a line of it, so it wraps", "", "Lunch",
    "W. words" };

static void put(Int32 n)
{
    if (end < seen + 190) {
        end = probeNumber(end, n);
        *end++ = ' ';
        *end = 0;
    }
}

static MemHandle text(const Char *from)
{
    MemHandle h = MemHandleNew(StrLen(from) + 1);

    StrCopy(MemHandleLock(h), from);
    MemHandleUnlock(h);
    return h;
}

static Err load(void *t, Int16 row, Int16 column, Boolean editable, MemHandle *h, Int16 *offset, Int16 *size, FieldType *field)
{
    *h = texts[TblGetRowID(t, row)];
    *offset = 0;
    *size = MemHandleSize(*h);
    return 0;
}

static Boolean save(void *t, Int16 row, Int16 column)
{
    *end++ = 's';
    put(row);
    return false;
}

static void bar(void *t, Int16 row, Int16 column, RectangleType *r)
{
    drawn++;
    WinDrawLine(r->topLeft.x + 1, r->topLeft.y + 1, r->topLeft.x + 1, r->topLeft.y + r->extent.y - 2);
}

static void row_(Int16 row, UInt16 which)
{
    TimeType time;

    time.hours = which % 24;
    time.minutes = which % 4 * 15;
    TblSetRowID(table, row, which);
    TblSetRowData(table, row, 1000UL + which);
    TblSetItemInt(table, row, 0, which % 5 == 4 ? noTime : TimeToInt(time));
}

static void fill(void)
{
    Int16 row, left = 84;
    FontID was = FntSetFont(FONT);

    for (row = 0; row < ROWS; row++) {
        Int16 at = top + row, high;

        if (at >= count || left < FntLineHeight()) {
            TblSetRowUsable(table, row, false);
            left = 0;
            continue;
        }
        high = FldCalcFieldHeight(MemHandleLock(texts[order[at]]), WIDE) * FntLineHeight();
        MemHandleUnlock(texts[order[at]]);
        if (high > left)
            high = left - left % FntLineHeight();
        left -= high;
        row_(row, order[at]);
        TblSetRowHeight(table, row, high);
        TblSetRowUsable(table, row, true);
        TblMarkRowInvalid(table, row);
    }
    FntSetFont(was);
    FrmUpdateScrollers(form, FrmGetObjectIndex(form, 2006), FrmGetObjectIndex(form, 2007), top > 0, top + ROWS < count);
}

/* A row edited, the insertion point at an offset, as the Date Book begins it. */
static void edit(Int16 row, UInt16 at)
{
    FieldType *field;

    TblReleaseFocus(table);
    TblUnhighlightSelection(table);
    FrmSetFocus(form, FrmGetObjectIndex(form, 2001));
    TblGrabFocus(table, row, 2);
    field = TblGetCurrentField(table);
    if (field) {
        FldGrabFocus(field);
        FldSetInsPtPosition(field, at);
    }
}

static void day(UInt16 which)
{
    Int16 i;

    TblReleaseFocus(table);
    TblUnhighlightSelection(table);
    top = 0;
    count = 3 + which * 3 % 11;
    for (i = 0; i < count; i++)
        order[i] = (which * 5 + i) % RECORDS;
    TblEraseTable(table);
    fill();
    TblDrawTable(table);
}

static void scroll(Int16 by)
{
    Int16 to = top + by;

    if (to > count - 2)
        to = count - 2;
    if (to < 0)
        to = 0;
    if (to == top)
        return;
    TblReleaseFocus(table);
    TblUnhighlightSelection(table);
    top = to;
    fill();
    TblRedrawTable(table);
}

/* A record of no text put in the day after the row edited, and edited. */
static void begin(void)
{
    Int16 row = 0, column, i;
    UInt16 which = made++ % RECORDS;

    if (TblGetCurrentField(table))
        TblGetSelection(table, &row, &column);
    TblReleaseFocus(table);
    if (row < 0 || top + row >= count)
        row = 0;
    if (count == RECORDS)
        return;
    for (i = count++; i > top + row; i--)
        order[i] = order[i - 1];
    order[top + row] = which;
    MemHandleResize(texts[which], 1);
    *(Char *) MemHandleLock(texts[which]) = 0;
    MemHandleUnlock(texts[which]);
    fill();
    TblRedrawTable(table);
    edit(row, 0);
}

/* The row edited taken out of the day. */
static void finish(void)
{
    Int16 row = 0, column, i;

    if (!TblGetCurrentField(table) || !TblGetSelection(table, &row, &column))
        return;
    TblReleaseFocus(table);
    TblUnhighlightSelection(table);
    if (top + row >= count || count < 2)
        return;
    for (i = top + row; i < count - 1; i++)
        order[i] = order[i + 1];
    count--;
    if (top && top >= count)
        top = count - 1;
    TblEraseTable(table);
    fill();
    TblDrawTable(table);
}

static Boolean handled(EventType *e)
{
    UInt16 id, chr;

    switch (e->eType) {
    case keyDownEvent:
        chr = e->data.keyDown.chr;
        if (chr != pageUpChr && chr != pageDownChr)
            return false;
        scroll(chr == pageUpChr ? 1 - ROWS : ROWS - 1);
        return true;
    case ctlRepeatEvent:
        scroll(e->data.ctlRepeat.controlID == 2006 ? -1 : 1);
        return false;
    case ctlSelectEvent:
        id = e->data.ctlSelect.controlID;
        if (id >= 2010)
            day(id - 2010);
        else if (id == 2003)
            begin();
        else if (id == 2004)
            finish();
        return true;
    default:
        return false;
    }
}

static void loop(UInt16 ticks)
{
    UInt32 until = TimGetTicks() + ticks;
    EventType e;
    Err error;
    UInt16 n;

    for (n = 0; n < 300; n++) {
        EvtGetEvent(&e, 3);
        if (e.eType == nilEvent) {
            if (TimGetTicks() >= until)
                break;
            continue;
        }
        /* The system's own, to look at the battery: it comes by the clock. */
        if (e.eType == keyDownEvent && e.data.keyDown.chr == lowBatteryChr)
            continue;
        /* As many as the processor has time for. */
        if (e.eType == penMoveEvent)
            n--;
        else if (e.eType != keyDownEvent && e.eType != ctlRepeatEvent) {
            put(e.eType);
            if (e.eType >= ctlEnterEvent)
                put(e.data.generic.datum[0]);
            if (e.eType == tblSelectEvent) {
                put(e.data.tblSelect.row);
                put(e.data.tblSelect.column);
            }
        }
        if (!SysHandleEvent(&e) && !MenuHandleEvent(0, &e, &error) && !handled(&e))
            FrmHandleEvent(form, &e);
    }
}

static void told(const Char *what)
{
    Char name[30];
    Char *p = probeResult;
    Int16 row = -1, column = -1;
    FieldType *field = TblGetCurrentField(table);
    Boolean on = InsPtEnabled();
    UInt16 found = 99;

    InsPtEnable(false);
    StrPrintF(name, "%d %s", step++, what);
    if (!TblGetSelection(table, &row, &column))
        row = column = -1;
    p = probeNumber(p, row);
    *p++ = ' ';
    p = probeNumber(p, column);
    *p++ = ' ';
    p = probeNumber(p, TblEditing(table));
    *p++ = ' ';
    p = probeNumber(p, field ? FldGetInsPtPosition(field) : -1);
    *p++ = ' ';
    p = probeNumber(p, field ? FldGetTextLength(field) : -1);
    *p++ = ' ';
    p = probeNumber(p, on);
    *p++ = ' ';
    p = probeNumber(p, drawn);
    *p++ = ' ';
    p = probeNumber(p, TblFindRowID(table, order[top + 1], &row) ? row : -1);
    *p++ = ' ';
    p = probeNumber(p, TblFindRowData(table, 1000UL + found, &row) ? row : -1);
    *p++ = ' ';
    p = probeNumber(p, TblGetLastUsableRow(table));
    for (row = 0; row < ROWS; row++) {
        *p++ = ' ';
        if (!TblRowUsable(table, row)) {
            *p++ = '-';
            continue;
        }
        p = probeNumber(p, TblGetRowID(table, row));
        *p++ = ':';
        p = probeNumber(p, TblGetRowHeight(table, row));
        *p++ = TblRowInvalid(table, row) ? '!' : '.';
    }
    *p++ = ' ';
    *p++ = '|';
    StrCopy(p, seen);
    probe("day", name, probeResult);
    picture(name);
    InsPtEnable(on);
    drawn = 0;
    end = seen;
    *end = 0;
}

static void pen(const Char *args, UInt16 ms)
{
    Char hold[8];

    probeNumber(hold, ms);
    probe("pen", args, hold);
}

static __attribute__((unused)) void tap(const Char *what, Int16 x, Int16 y)
{
    Char args[40];

    StrPrintF(args, "tap %d %d after 50", x, y);
    pen(args, 100);
    loop(35);
    told(what);
}

static __attribute__((unused)) void drag(Int16 x, Int16 y, Int16 x2, Int16 y2)
{
    Char args[50];

    StrPrintF(args, "stroke %d,%d %d,%d after 50", x, y, x2, y2);
    pen(args, 400);
    loop(115);
    told("drag");
}

static __attribute__((unused)) void type(const Char *keys)
{
    const Char *c;

    for (c = keys; *c; c++) {
        EvtEnqueueKey((UInt8) *c, 0, 0);
        loop(0);
    }
    told("type");
}

static __attribute__((unused)) void press(UInt16 key)
{
    EvtEnqueueKey(key, 0, 0);
    loop(0);
    told("press");
}

static __attribute__((unused)) void grab(Int16 row, UInt16 at)
{
    if (TblRowUsable(table, row)) {
        UInt16 length = MemHandleSize(texts[TblGetRowID(table, row)]) - 1;

        edit(row, at > length ? length : at);
    }
    loop(0);
    told("grab");
}

static __attribute__((unused)) void release(void)
{
    TblReleaseFocus(table);
    loop(0);
    told("release");
}

/* A row kept from being tapped, or from growing, or its item marked. */
static __attribute__((unused)) void flag(Int16 row, UInt16 which, Boolean on)
{
    if (which == 0)
        TblSetRowSelectable(table, row, on);
    else if (which == 1)
        TblSetRowStaticHeight(table, row, on);
    else
        TblSetColumnEditIndicator(table, 0, on);
    told("flag");
}

static __attribute__((unused)) void invalid(Int16 row, UInt16 which)
{
    TblReleaseFocus(table);
    if (which == 0)
        TblMarkRowInvalid(table, row);
    else if (which == 1)
        TblMarkTableInvalid(table);
    else if (which == 2 && TblRowUsable(table, row))
        TblSelectItem(table, row, 0);
    else
        TblUnhighlightSelection(table);
    TblRedrawTable(table);
    loop(0);
    told("invalid");
}

/* A row put in by the table itself, a record's given it. */
static __attribute__((unused)) void insert(Int16 row)
{
    TblReleaseFocus(table);
    TblUnhighlightSelection(table);
    TblInsertRow(table, row);
    row_(row, made % RECORDS);
    TblSetRowHeight(table, row, 14);
    TblSetRowUsable(table, row, true);
    TblMarkTableInvalid(table);
    TblRedrawTable(table);
    loop(0);
    told("insert");
}

static __attribute__((unused)) void remove_(Int16 row)
{
    TblReleaseFocus(table);
    TblUnhighlightSelection(table);
    TblRemoveRow(table, row);
    TblMarkTableInvalid(table);
    TblRedrawTable(table);
    loop(0);
    told("remove");
}

static __attribute__((unused)) void redraw(void)
{
    TblReleaseFocus(table);
    TblEraseTable(table);
    fill();
    TblDrawTable(table);
    loop(0);
    told("redraw");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    for (i = 0; i < RECORDS; i++)
        texts[i] = text(words[i % 6]);
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2001));
    for (i = 0; i < ROWS; i++) {
        TblSetItemStyle(table, i, 0, timeTableItem);
        TblSetItemStyle(table, i, 1, customTableItem);
        TblSetItemStyle(table, i, 2, narrowTextTableItem);
        TblSetItemFont(table, i, 2, FONT);
        TblSetItemInt(table, i, 2, 20);
    }
    for (i = 0; i < 3; i++)
        TblSetColumnUsable(table, i, true);
    TblSetColumnSpacing(table, 0, 5);
    TblSetCustomDrawProcedure(table, 1, bar);
    TblSetLoadDataProcedure(table, 2, load);
    TblSetSaveDataProcedure(table, 2, save);
    FrmSetControlGroupSelection(form, 1, 2013);
    count = 7;
    for (i = 0; i < count; i++)
        order[i] = i;
    made = 12;
    fill();
    FrmDrawForm(form);
    loop(0);
    told("open");
    grab(0, 7);
    tap("text", 157, 67);
    tap("text", 140, 75);
    type("a");
    tap("text", 134, 87);
    grab(3, 11);
    tap("text", 118, 46);
    drag(121, 47, 80, 51);
    invalid(3, 0);
    tap("delete", 55, 153);
    tap("day", 123, 7);
    type(" WMW");
    tap("text", 112, 49);
    grab(2, 8);
    tap("arrows", 150, 147);
    tap("delete", 55, 153);
    drag(144, 21, 56, 27);
    grab(1, 8);
    type("bMWi ");
    press(pageUpChr);
    grab(1, 8);
    type("WWb");
    insert(2);
    release();
    redraw();
    invalid(1, 1);
    tap("delete", 55, 153);
    type("gypsy quay ");
    flag(1, 1, 0);
    tap("delete", 55, 153);
    tap("delete", 55, 153);
    tap("delete", 55, 153);
    type("\b\b\b");
    invalid(2, 3);
    tap("day", 75, 7);
    type("Mmmm ");
    tap("text", 79, 20);
    tap("new", 16, 153);
    insert(4);
    type("W.");
    tap("text", 101, 91);
    flag(1, 0, 0);
    press(leftArrowChr);
    tap("delete", 55, 153);
    tap("new", 16, 153);
    type("WWaMbi");
    probeEnd();
    return 0;
}
