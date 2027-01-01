/*
 * A program of a table of records as To Do's has it, a tick box, a
 * priority and a text edited in place in 8 rows, made in a pseudo-random order,
 * seed 5, run by an event loop: 50 steps, each a tap, a drag, keys, the
 * records paged, the focus let go or the table drawn again. After each the
 * events that came, what is selected and edited, the rows' heights, and
 * the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

#define ROWS 8
#define RECORDS 14
#define WIDE 110
#define FONT 1

static FormType *form;
static TableType *table;
static MemHandle texts[RECORDS];
static UInt8 ticked[RECORDS], second[RECORDS];
static Int16 top;
static UInt16 step;
static Char seen[200];
static Char *end = seen;

static const Char *const words[] = { "One", "gypsy quay", "A longer text than fits on a line of it, so it wraps", "", "Fifth\nof two lines",
    "W. words" };

static void put(Int32 n)
{
    if (end < seen + 180) {
        end = probeNumber(end, n);
        *end++ = ' ';
        *end = 0;
    }
}

static Err load(void *t, Int16 row, Int16 column, Boolean editable, MemHandle *text, Int16 *offset, Int16 *size, FieldType *field)
{
    *text = texts[TblGetRowID(t, row)];
    *offset = 0;
    *size = MemHandleSize(*text);
    return 0;
}

static Boolean save(void *t, Int16 row, Int16 column)
{
    *end++ = 's';
    put(row);
    return false;
}

static void fill(void)
{
    Int16 row, left = 103;
    FontID was = FntSetFont(FONT);

    for (row = 0; row < ROWS; row++) {
        Int16 at = top + row, high;

        if (at >= RECORDS || left < FntLineHeight()) {
            TblSetRowUsable(table, row, false);
            left = 0;
            continue;
        }
        high = FldCalcFieldHeight(MemHandleLock(texts[at]), WIDE) * FntLineHeight();
        MemHandleUnlock(texts[at]);
        if (high > left)
            high = left - left % FntLineHeight();
        left -= high;
        TblSetRowID(table, row, at);
        TblSetRowHeight(table, row, high);
        TblSetRowUsable(table, row, true);
        TblSetItemInt(table, row, 0, ticked[at]);
        TblSetItemInt(table, row, 1, second[at]);
        TblMarkRowInvalid(table, row);
    }
    FntSetFont(was);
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
        if (e.eType == keyDownEvent && e.data.keyDown.chr > 255)
            continue;
        /* As many as the processor has time for. */
        if (e.eType == penMoveEvent)
            n--;
        if (e.eType != penMoveEvent && e.eType != keyDownEvent)
            put(e.eType);
        if (e.eType >= ctlEnterEvent)
            put(e.data.generic.datum[0]);
        if (e.eType == tblSelectEvent) {
            Int16 row = e.data.tblSelect.row, column = e.data.tblSelect.column;

            put(row);
            put(column);
            if (column == 0)
                ticked[TblGetRowID(table, row)] = TblGetItemInt(table, row, 0);
            if (column == 1)
                second[TblGetRowID(table, row)] = TblGetItemInt(table, row, 1);
        }
        if (!SysHandleEvent(&e) && !MenuHandleEvent(0, &e, &error))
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
    for (row = 0; row < ROWS; row++) {
        *p++ = ' ';
        p = probeNumber(p, TblRowUsable(table, row) ? TblGetRowHeight(table, row) : 0);
    }
    *p++ = ' ';
    *p++ = '|';
    StrCopy(p, seen);
    probe("table", name, probeResult);
    picture(name);
    InsPtEnable(on);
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

/* On a popup trigger, and then off the list it opens. */
static __attribute__((unused)) void tap2(Int16 x, Int16 y)
{
    Char args[40];

    StrPrintF(args, "tap %d %d after 50", x, y);
    pen(args, 100);
    pen("tap 156 158 after 900", 100);
    loop(130);
    told("trigger");
}

static __attribute__((unused)) void drag(Int16 x, Int16 y, Int16 x2, Int16 y2)
{
    Char args[50];

    StrPrintF(args, "stroke %d,%d %d,%d after 50", x, y, x2, y2);
    pen(args, 400);
    loop(65);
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

static __attribute__((unused)) void page(Int16 by)
{
    TblReleaseFocus(table);
    top += by;
    if (top > RECORDS - 3)
        top = RECORDS - 3;
    if (top < 0)
        top = 0;
    fill();
    TblUnhighlightSelection(table);
    TblRedrawTable(table);
    loop(0);
    told("page");
}

static __attribute__((unused)) void release(void)
{
    TblReleaseFocus(table);
    loop(0);
    told("release");
}

static __attribute__((unused)) void unhighlight(void)
{
    TblUnhighlightSelection(table);
    loop(0);
    told("unhighlight");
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
    for (i = 0; i < RECORDS; i++) {
        texts[i] = MemHandleNew(StrLen(words[i % 6]) + 1);
        StrCopy(MemHandleLock(texts[i]), words[i % 6]);
        MemHandleUnlock(texts[i]);
        ticked[i] = i % 3 == 1;
        second[i] = i % 3;
    }
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2001));
    for (i = 0; i < ROWS; i++) {
        TblSetItemStyle(table, i, 0, checkboxTableItem);
        TblSetItemStyle(table, i, 1, numericTableItem);
        TblSetItemStyle(table, i, 2, textWithNoteTableItem);
        TblSetItemFont(table, i, 2, FONT);
    }
    for (i = 0; i < 3; i++)
        TblSetColumnUsable(table, i, true);
    TblSetLoadDataProcedure(table, 2, load);
    TblSetSaveDataProcedure(table, 2, save);
    fill();
    FrmDrawForm(form);
    loop(0);
    told("open");
    type("\b\b\b");
    tap("second", 15, 101);
    tap("box", 6, 32);
    press(rightArrowChr);
    page(3);
    tap("second", 20, 19);
    type("longer than that");
    type("gypsy quay ");
    tap("text", 112, 97);
    type("\b\b\b");
    tap("text", 33, 18);
    tap("box", 4, 117);
    tap("box", 5, 39);
    type("..bb.");
    tap("box", 5, 67);
    tap("text", 86, 64);
    tap("box", 5, 36);
    tap("text", 71, 60);
    release();
    tap("text", 119, 94);
    tap("any", 18, 81);
    type(".ibM");
    press(downArrowChr);
    tap("text", 35, 50);
    redraw();
    type("Mmmm ");
    type(" aMa.");
    tap("box", 4, 97);
    tap("text", 64, 114);
    type("\b\b\b");
    drag(100, 63, 65, 74);
    tap("text", 128, 93);
    type("M");
    tap("text", 76, 44);
    drag(79, 96, 51, 103);
    type("ai.ii");
    tap("box", 2, 120);
    unhighlight();
    redraw();
    type(".a");
    tap("text", 101, 94);
    type("longer than that");
    redraw();
    type(".Mba");
    unhighlight();
    press(downArrowChr);
    tap("text", 105, 111);
    tap("text", 133, 98);
    type("longer than that");
    type("longer than that");
    probeEnd();
    return 0;
}
