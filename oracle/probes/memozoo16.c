/*
 * A program as Memo Pad's edit view, made in a pseudo-random order, seed
 * 16: a field of 7 lines with a scroll bar, a category popup, menus and
 * their shortcuts, and lines of the program's own drawn over the form. 40
 * steps of an event loop, each a tap, a drag, keys, a page, the scroll bar,
 * a menu's item or the popup's. After each the events that came, the
 * insertion point, the selection, the field's scrolling and the bar's, and
 * the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static FieldType *field;
static ScrollBarType *bar;
static UInt16 step, record;
static Char seen[200];
static Char *end = seen;

static const Char *const memos[] = {
    "Things to do\n\nCall about the gypsy quay, then write down what was said of it and when.\nMilk\nBread\nTwo lemons\n\n"
    "A paragraph that goes on for some lines, as the ones of a memo do, and then for some more of them.\nAnother\nLast but one\n"
    "The last line",
    "Short",
    "One\nTwo\nThree\nFour\nFive\nSix\nSeven\nEight\nNine\nTen\nEleven\nTwelve\nThirteen\nFourteen\nFifteen\nSixteen\nSeventeen" };

static void put(Int32 n)
{
    if (end < seen + 180) {
        end = probeNumber(end, n);
        *end++ = ' ';
        *end = 0;
    }
}

/* The bar made the field's, as Memo Pad does. */
static void bars(void)
{
    UInt16 at, all, shown, most = 0;

    FldGetScrollValues(field, &at, &all, &shown);
    if (all > shown)
        most = all - shown;
    else if (at)
        most = at;
    SclSetScrollBar(bar, at, 0, most, shown ? shown - 1 : 0);
}

static void scrolled(Int16 by)
{
    if (by < 0)
        FldScrollField(field, -by, winUp);
    else if (by > 0)
        FldScrollField(field, by, winDown);
}

static void other(void)
{
    MemHandle text = MemHandleNew(StrLen(memos[record % 3]) + 1), was = FldGetTextHandle(field);

    StrCopy(MemHandleLock(text), memos[record++ % 3]);
    MemHandleUnlock(text);
    FldSetTextHandle(field, text);
    if (was)
        MemHandleFree(was);
    FldDrawField(field);
    bars();
}

static void lines(Int16 x, Int16 y, Int16 w, Int16 h, UInt16 kind)
{
    RectangleType r;

    RctSetRectangle(&r, x, y, w, h);
    if (kind == 0)
        WinDrawRectangleFrame(simpleFrame, &r);
    else if (kind == 1)
        WinDrawLine(x, y, x + w, y + h);
    else
        WinInvertRectangle(&r, 3);
}

static Boolean handled(EventType *e)
{
    UInt16 at, all, shown;

    switch (e->eType) {
    case sclRepeatEvent:
        scrolled(e->data.sclRepeat.newValue - e->data.sclRepeat.value);
        return false;
    case fldChangedEvent:
        bars();
        return true;
    case keyDownEvent:
        if (e->data.keyDown.chr != pageUpChr && e->data.keyDown.chr != pageDownChr)
            return false;
        FldGetScrollValues(field, &at, &all, &shown);
        scrolled(e->data.keyDown.chr == pageUpChr ? 1 - (Int16) shown : (Int16) shown - 1);
        bars();
        return true;
    case ctlSelectEvent:
        if (e->data.ctlSelect.controlID == 2006)
            other();
        return e->data.ctlSelect.controlID != 2003;
    case menuEvent:
        switch (e->data.menu.itemID) {
        case 1101: other(); break;
        case 1102: FldSetScrollPosition(field, 0); bars(); break;
        case 1103: lines(20, 30, 90, 40, 0); break;
        case 1201: FldUndo(field); break;
        case 1202: FldCut(field); break;
        case 1203: FldCopy(field); break;
        case 1204: FldPaste(field); break;
        case 1205: FldSetSelection(field, 0, FldGetTextLength(field)); break;
        }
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
        if (e.eType == penMoveEvent || e.eType == sclRepeatEvent)
            n--;
        else if (e.eType != keyDownEvent) {
            put(e.eType);
            if (e.eType >= ctlEnterEvent)
                put(e.data.generic.datum[0]);
        }
        if (!SysHandleEvent(&e) && !MenuHandleEvent(0, &e, &error) && !handled(&e))
            FrmHandleEvent(form, &e);
    }
}

static void told(const Char *what)
{
    Char name[30];
    Char *p = probeResult;
    UInt16 from, to, at, all, shown;
    Int16 value, least, most, size;
    Boolean on = InsPtEnabled();

    InsPtEnable(false);
    StrPrintF(name, "%d %s", step++, what);
    FldGetSelection(field, &from, &to);
    FldGetScrollValues(field, &at, &all, &shown);
    SclGetScrollBar(bar, &value, &least, &most, &size);
    p = probeNumber(p, FldGetInsPtPosition(field));
    *p++ = ' ';
    p = probeNumber(p, from);
    *p++ = ' ';
    p = probeNumber(p, to);
    *p++ = ' ';
    p = probeNumber(p, FldGetTextLength(field));
    *p++ = ' ';
    p = probeNumber(p, on);
    *p++ = ',';
    p = probeNumber(p, FldGetScrollPosition(field));
    *p++ = ' ';
    p = probeNumber(p, at);
    *p++ = ' ';
    p = probeNumber(p, all);
    *p++ = ' ';
    p = probeNumber(p, shown);
    *p++ = ',';
    p = probeNumber(p, value);
    *p++ = ' ';
    p = probeNumber(p, most);
    *p++ = ' ';
    p = probeNumber(p, size);
    *p++ = ' ';
    *p++ = '|';
    StrCopy(p, seen);
    probe("memo", name, probeResult);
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

static __attribute__((unused)) void drag(const Char *what, Int16 x, Int16 y, Int16 x2, Int16 y2)
{
    Char args[50];

    StrPrintF(args, "stroke %d,%d %d,%d after 50", x, y, x2, y2);
    pen(args, 400);
    loop(115);
    told(what);
}

/* The menu bar called, a menu's title tapped, then its item, or off it. */
static __attribute__((unused)) void item(Int16 title, Int16 y)
{
    Char args[40];

    EvtEnqueueKey(menuChr, 0, commandKeyMask);
    StrPrintF(args, "tap %d 6 after 400", title);
    pen(args, 100);
    StrPrintF(args, "tap %d %d after 1000", title + 4, y);
    pen(args, 100);
    loop(140);
    told("item");
}

/* The category popup, and a tap in its list or off it. */
static __attribute__((unused)) void popup(Int16 x, Int16 y)
{
    Char args[40];

    pen("tap 115 7 after 50", 100);
    StrPrintF(args, "tap %d %d after 900", x, y);
    pen(args, 100);
    loop(130);
    told("popup");
}

static __attribute__((unused)) void ink(Int16 x, Int16 y, Int16 w, Int16 h, UInt16 kind)
{
    lines(x, y, w, h, kind);
    told("ink");
}

static __attribute__((unused)) void type(const Char *keys)
{
    const Char *c;

    for (c = keys; *c; c++) {
        UInt16 from, to;

        FldGetSelection(field, &from, &to);
        if (to - from > 99)
            pen(step & 1 ? "tap 24 146 after 400" : "tap 66 146 after 400", 100);
        EvtEnqueueKey((UInt8) *c, 0, 0);
        loop(to - from > 99 ? 60 : 0);
    }
    told("type");
}

static __attribute__((unused)) void press(UInt16 key, UInt16 modifiers)
{
    EvtEnqueueKey(key, 0, modifiers);
    loop(0);
    told("press");
}

/* The command stroke, then a letter, or none: what shows of it, then the
 * same once that has gone. */
static __attribute__((unused)) void shortcut(UInt16 letter)
{
    EvtEnqueueKey(commandChr, 0, commandKeyMask);
    loop(20);
    if (letter)
        EvtEnqueueKey(letter, 0, 0);
    loop(10);
    told("short");
    loop(180);
    told("gone");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    ClipboardAddItem(clipboardText, "clip ", 5);
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    FrmSetMenu(form, 1000);
    field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2001));
    bar = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2002));
    FrmDrawForm(form);
    other();
    FrmSetFocus(form, FrmGetObjectIndex(form, 2001));
    loop(0);
    told("open");
    shortcut('O');
    shortcut('c');
    drag("drag", 4, 55, 79, 77);
    item(50, 20);
    drag("drag", 66, 20, 41, 41);
    tap("tap", 120, 76);
    drag("pull", 156, 72, 156, 59);
    shortcut('o');
    shortcut('U');
    drag("pull", 156, 62, 156, 36);
    tap("tap", 135, 65);
    tap("bar", 156, 113);
    item(12, 20);
    ink(107, 127, 5, 28, 1);
    type("\n");
    ink(90, 61, 30, 13, 0);
    tap("tap", 104, 95);
    item(12, 20);
    item(12, 42);
    type("\n\n");
    tap("tap", 31, 112);
    type(".ibbWa");
    tap("bar", 156, 20);
    press(rightArrowChr, 0);
    tap("tap", 105, 77);
    popup(100, 8);
    tap("tap", 52, 72);
    tap("bar", 156, 20);
    type("\n");
    drag("pull", 156, 81, 156, 44);
    shortcut('Z');
    type("\b\b\b");
    tap("button", 16, 153);
    shortcut(0);
    shortcut('S');
    tap("tap", 126, 56);
    drag("pull", 156, 65, 156, 89);
    tap("bar", 156, 20);
    popup(20, 8);
    type("Mmmm ");
    probeEnd();
    return 0;
}
