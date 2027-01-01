/*
 * 4 forms of a field of several lines over labels, made in a pseudo-random
 * order, seed 1, and 14 calls of each: the pen put down in it, or dragged
 * over it or out of it, a key typed, text selected or the field scrolled. After each the insertion point,
 * the text's length and where it is scrolled to, and the screen by hash
 * (picture.h), which tells by the labels left which lines were drawn again.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static FieldType *field;
static UInt16 step;

static void told(const Char *what, UInt16 value)
{
    Char name[30];
    Char *p;
    UInt16 from, to;
    Boolean on = InsPtEnabled();

    InsPtEnable(false);
    StrPrintF(name, "%d %s %d", step++, what, value);
    p = probeNumber(probeResult, FldGetInsPtPosition(field));
    *p++ = ' ';
    p = probeNumber(p, FldGetTextLength(field));
    *p++ = ' ';
    p = probeNumber(p, FldGetScrollPosition(field));
    *p++ = ' ';
    FldGetSelection(field, &from, &to);
    p = probeNumber(p, from);
    *p++ = ' ';
    p = probeNumber(p, to);
    *p = 0;
    probe("under", name, probeResult);
    picture(name);
    InsPtEnable(on);
}

static __attribute__((unused)) void key(UInt16 chr)
{
    EventType e;

    MemSet(&e, sizeof e, 0);
    e.eType = keyDownEvent;
    e.data.keyDown.chr = chr;
    FldHandleEvent(field, &e);
    told("key", chr);
}

static void drag(Int16 x, Int16 y, Int16 x2, Int16 y2, UInt16 ms)
{
    Char args[50], hold[8];
    UInt32 until = TimGetTicks() + 20 + ms / 10;
    EventType e;

    if (x2)
        StrPrintF(args, "stroke %d,%d %d,%d after 50", x, y, x2, y2);
    else
        StrPrintF(args, "tap %d %d after 50", x, y);
    probeNumber(hold, ms);
    probe("pen", args, hold);
    do {
        EvtGetEvent(&e, 3);
        if (e.eType == penDownEvent || e.eType == penUpEvent || e.eType == fldEnterEvent)
            FldHandleEvent(field, &e);
    } while (TimGetTicks() < until);
    told(x2 ? "drag" : "tap", step);
}

static __attribute__((unused)) void at(UInt16 place)
{
    UInt16 length = FldGetTextLength(field);

    FldSetInsPtPosition(field, place < length ? place : length);
    told("at", place);
}

static __attribute__((unused)) void scrolled(UInt16 lines, WinDirectionType way)
{
    /* Past its last line a field is broken from where it then begins. */
    if (FldScrollable(field, way))
        FldScrollField(field, lines, way);
    told(way == winUp ? "up" : "down", lines);
}

static __attribute__((unused)) void insert(const Char *text)
{
    FldInsert(field, text, StrLen(text));
    told("insert", StrLen(text));
}

static UInt16 kept(UInt16 place)
{
    UInt16 length = FldGetTextLength(field);

    return place < length ? place : length;
}

static __attribute__((unused)) void take(UInt16 from, UInt16 count)
{
    FldDelete(field, kept(from), kept(from + count));
    told("delete", from);
}

static __attribute__((unused)) void chosen(UInt16 from, UInt16 count)
{
    FldSetSelection(field, kept(from), kept(from + count));
    told("select", from);
}

static void open(UInt16 id, const Char *text)
{
    form = FrmInitForm(id);
    FrmSetActiveForm(form);
    field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id + 20));
    FldInsert(field, text, StrLen(text));
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, id + 20));
    told("open", id);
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
    open(2000, "gypsy quay gypsy gypsy longer than that i some");
    drag(125, 94, 37, 46, 800);
    scrolled(1, winUp);
    key(10);
    chosen(32, 7);
    drag(124, 108, 0, 0, 100);
    drag(56, 59, 139, 87, 300);
    drag(49, 74, 118, 118, 300);
    drag(102, 88, 39, 43, 500);
    drag(80, 26, 132, 28, 800);
    drag(92, 73, 0, 0, 100);
    drag(39, 44, 0, 0, 100);
    drag(47, 24, 0, 0, 100);
    key(8);
    drag(87, 93, 71, 74, 800);
    leave();
    open(2100, "i some words of words of some longer than that some");
    key(8);
    key(8);
    drag(71, 33, 48, 67, 500);
    drag(48, 26, 54, 32, 300);
    drag(74, 57, 0, 0, 100);
    key(32);
    drag(129, 36, 97, 77, 500);
    drag(93, 66, 58, 8, 800);
    drag(144, 17, 62, 17, 300);
    key(77);
    drag(130, 48, 120, 43, 300);
    drag(142, 60, 0, 0, 100);
    drag(97, 30, 0, 0, 100);
    drag(123, 17, 0, 0, 100);
    leave();
    open(2200, "quay Mmm i");
    drag(55, 48, 92, 40, 300);
    drag(39, 71, 149, 67, 800);
    drag(139, 91, 0, 0, 100);
    drag(31, 28, 30, 15, 500);
    key(8);
    drag(144, 55, 103, 66, 500);
    drag(140, 40, 150, 36, 500);
    drag(112, 41, 41, 103, 300);
    drag(72, 33, 0, 0, 100);
    drag(108, 60, 153, 91, 500);
    chosen(17, 2);
    key(8);
    drag(90, 24, 12, 34, 300);
    drag(76, 76, 50, 37, 800);
    leave();
    open(2300, "i words of longer than that");
    drag(100, 69, 100, 32, 500);
    key(8);
    scrolled(2, winDown);
    drag(99, 52, 120, 118, 800);
    drag(88, 68, 53, 71, 500);
    drag(66, 49, 0, 0, 100);
    drag(58, 77, 96, 103, 300);
    drag(121, 81, 60, 105, 300);
    drag(76, 58, 91, 131, 300);
    chosen(13, 3);
    drag(61, 80, 0, 0, 100);
    scrolled(2, winUp);
    drag(95, 95, 119, 32, 500);
    key(8);
    leave();
    probeEnd();
    return 0;
}
