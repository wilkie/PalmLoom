/*
 * A program as the Address Book's list, made in a pseudo-random order, seed
 * 7: a table of 7 rows it draws itself, a field that looks a name up as
 * it is typed in, a category popup and arrows. 50 steps of an event loop,
 * each a tap, a drag over the rows, keys, a page or the popup's. After each
 * the events that came, the rows drawn and in which bounds, the first name
 * shown, the selection, the field, and the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

#define ROWS 7
#define COLUMNS 1
#define FONT 1
#define NOTE 0
#define NAMES 44

static FormType *form;
static TableType *table;
static FieldType *field;
static UInt16 step, top, count, drawn, last;
static UInt8 shown[NAMES];
static UInt16 category;
static Char seen[200];
static Char *end = seen;

static const Char *const names[NAMES] = { "Abbott, Ann", "Archer", "Arden, M.", "Baker, Bill and all the Bakers of the street",
    "Banks", "Barrow, Jo", "Bell", "Carter", "Chase, Di", "Cole", "Cooper, Y. gypsy quay", "Dale", "Dodd, Will", "Doe, Jane", "Dove",
    "Ellis", "Finch", "Ford, Guy", "Gale", "Grant", "Green, W.", "Grey", "Hall", "Hill, Molly", "Hope", "Ives", "James", "King, Q.",
    "Lane", "Marsh", "Mason, Wm.", "Moon", "Moore", "Nash", "Owen", "Page", "Quill", "Reed, Jay", "Shaw", "Smith, John Jacob",
    "Smythe", "Stone", "West", "Young" };
static const Char *const numbers[4] = { "555-0143 W", "", "01632 960 %d H", "555-0199 M" };

static void put(Int32 n)
{
    if (end < seen + 170) {
        end = probeNumber(end, n);
        *end++ = ' ';
        *end = 0;
    }
}

/* A row as the Address Book draws it: the name cut short to leave room for
 * the number at the right. */
static void draw(void *t, Int16 row, Int16 column, RectangleType *r)
{
    UInt16 which = TblGetRowID(t, row);
    FontID was = FntSetFont(FONT);
    const Char *text = names[which], *number = numbers[which % 4];
    Int16 wide = r->extent.x, length = StrLen(text), right = 0;
    Boolean fits;

    drawn++;
    last = r->topLeft.y * 256 + r->extent.y;
    if (column == 1) {
        WinDrawLine(r->topLeft.x + 2, r->topLeft.y + 2, r->topLeft.x + 2 + which % 9, r->topLeft.y + 6);
        FntSetFont(was);
        return;
    }
    if (NOTE)
        wide -= 8;
    if (*number) {
        right = FntCharsWidth(number, StrLen(number));
        WinDrawChars(number, StrLen(number), r->topLeft.x + wide - right, r->topLeft.y);
        right += 4;
    }
    wide -= right;
    FntCharsInWidth(text, &wide, &length, &fits);
    WinDrawChars(text, length, r->topLeft.x, r->topLeft.y);
    if (!fits)
        WinDrawChars("...", 3, r->topLeft.x + wide, r->topLeft.y);
    if (NOTE && which % 3 == 0) {
        FntSetFont(symbolFont);
        WinDrawChars("\013", 1, r->topLeft.x + r->extent.x - 7, r->topLeft.y);
    }
    FntSetFont(was);
}

/* The rows given their names from the first shown on. */
static void fill(void)
{
    Int16 row;

    for (row = 0; row < ROWS; row++) {
        if (top + row < count) {
            TblSetRowID(table, row, shown[top + row]);
            TblSetRowUsable(table, row, true);
        } else
            TblSetRowUsable(table, row, false);
        TblMarkRowInvalid(table, row);
    }
    FrmUpdateScrollers(form, FrmGetObjectIndex(form, 2006), FrmGetObjectIndex(form, 2007), top > 0, top + ROWS < count);
}

static void choose(UInt16 which)
{
    UInt16 i;

    category = which;
    top = count = 0;
    for (i = 0; i < NAMES; i++)
        if (!which || i % 3 + 1 == which)
            shown[count++] = i;
    fill();
}

static void scroll(Int16 by)
{
    Int16 to = (Int16) top + by, was = top;

    if (to > (Int16) count - ROWS)
        to = (Int16) count - ROWS;
    if (to < 0)
        to = 0;
    top = to;
    if (to != was) {
        TblUnhighlightSelection(table);
        fill();
        TblRedrawTable(table);
    }
}

/* The first name that begins with what the field has, shown and selected;
 * none, and the character typed last is taken back. */
static void look(void)
{
    const Char *text = FldGetTextPtr(field);
    UInt16 i, length = FldGetTextLength(field);

    if (!text || !length) {
        TblUnhighlightSelection(table);
        return;
    }
    for (i = 0; i < count; i++)
        if (!StrNCaselessCompare(names[shown[i]], text, length))
            break;
    if (i == count) {
        FldDelete(field, length - 1, length);
        return;
    }
    if (i < top || i >= top + ROWS) {
        top = i;
        fill();
        TblUnhighlightSelection(table);
        TblRedrawTable(table);
    }
    TblSelectItem(table, i - top, 0);
}

static Boolean handled(EventType *e)
{
    UInt16 chr;

    switch (e->eType) {
    case keyDownEvent:
        chr = e->data.keyDown.chr;
        if (chr == pageUpChr || chr == pageDownChr) {
            scroll(chr == pageUpChr ? 1 - ROWS : ROWS - 1);
            return true;
        }
        if (FrmHandleEvent(form, e) && (chr >= 32 || chr == backspaceChr))
            look();
        return true;
    case ctlRepeatEvent:
        scroll(e->data.ctlRepeat.controlID == 2006 ? 1 - ROWS : ROWS - 1);
        return false;
    case popSelectEvent:
        TblUnhighlightSelection(table);
        TblEraseTable(table);
        choose(e->data.popSelect.selection);
        TblDrawTable(table);
        return false;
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
            if (e.eType == tblSelectEvent || e.eType == tblEnterEvent) {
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
    Boolean on = InsPtEnabled();

    InsPtEnable(false);
    StrPrintF(name, "%d %s", step++, what);
    if (!TblGetSelection(table, &row, &column))
        row = column = -1;
    p = probeNumber(p, top);
    *p++ = ' ';
    p = probeNumber(p, count);
    *p++ = ' ';
    p = probeNumber(p, row);
    *p++ = ' ';
    p = probeNumber(p, column);
    *p++ = ' ';
    p = probeNumber(p, drawn);
    *p++ = ' ';
    p = probeNumber(p, last);
    *p++ = ' ';
    p = probeNumber(p, FldGetInsPtPosition(field));
    *p++ = ' ';
    p = probeNumber(p, FldGetTextLength(field));
    *p++ = ' ';
    p = probeNumber(p, on);
    *p++ = ' ';
    *p++ = '|';
    StrCopy(p, seen);
    probe("names", name, probeResult);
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

static __attribute__((unused)) void tap(const Char *what, Int16 x, Int16 y, UInt16 ms)
{
    Char args[40];

    StrPrintF(args, "tap %d %d after 50", x, y);
    pen(args, ms);
    loop(30 + ms / 10);
    told(what);
}

static __attribute__((unused)) void drag(const Char *what, Int16 x, Int16 y, Int16 x2, Int16 y2)
{
    Char args[50];

    StrPrintF(args, "stroke %d,%d %d,%d after 50", x, y, x2, y2);
    pen(args, 400);
    loop(115);
    told(what);
}

static __attribute__((unused)) void popup(Int16 x, Int16 y)
{
    Char args[40];

    pen("tap 115 7 after 50", 100);
    StrPrintF(args, "tap %d %d after 900", x, y);
    pen(args, 100);
    loop(130);
    told("popup");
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

static __attribute__((unused)) void clear(void)
{
    FldDelete(field, 0, FldGetTextLength(field));
    TblUnhighlightSelection(table);
    loop(0);
    told("clear");
}

static __attribute__((unused)) void redraw(void)
{
    TblEraseTable(table);
    TblDrawTable(table);
    told("redraw");
}

static __attribute__((unused)) void unlight(void)
{
    TblUnhighlightSelection(table);
    told("unlight");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 i, j;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2001));
    field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2002));
    for (j = 0; j < COLUMNS; j++) {
        for (i = 0; i < ROWS; i++)
            TblSetItemStyle(table, i, j, customTableItem);
        TblSetCustomDrawProcedure(table, j, draw);
        TblSetColumnUsable(table, j, true);
    }
    for (i = 0; i < ROWS; i++)
        TblSetRowHeight(table, i, 11);
    choose(0);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 2002));
    loop(0);
    told("open");
    press(pageUpChr);
    tap("row", 24, 73, 100);
    type("\b");
    tap("hold", 150, 147, 1100);
    type("q");
    tap("row", 58, 23, 100);
    tap("hold", 150, 156, 1100);
    drag("drag", 140, 33, 148, 87);
    press(leftArrowChr);
    type("c");
    press(pageDownChr);
    popup(120, 40);
    press(pageDownChr);
    type("c");
    press(pageDownChr);
    type("c");
    drag("drag", 133, 71, 44, 35);
    tap("arrow", 150, 147, 100);
    redraw();
    unlight();
    tap("field", 65, 152, 100);
    press(pageUpChr);
    type("ba");
    tap("button", 124, 153, 100);
    popup(20, 29);
    tap("row", 120, 63, 100);
    drag("drag", 158, 32, 158, 43);
    redraw();
    tap("button", 124, 153, 100);
    type("\b");
    clear();
    type("s");
    tap("field", 71, 152, 100);
    type("\b");
    drag("drag", 40, 47, 40, 78);
    press(rightArrowChr);
    type("B");
    tap("hold", 150, 156, 1100);
    drag("drag", 133, 24, 118, 66);
    type("\b\b");
    popup(110, 8);
    type("do");
    type("do");
    tap("row", 147, 37, 100);
    tap("hold", 150, 147, 1100);
    tap("row", 55, 66, 100);
    drag("drag", 66, 62, 156, 76);
    drag("drag", 31, 80, 121, 77);
    type("do");
    tap("button", 124, 153, 100);
    probeEnd();
    return 0;
}
