/*
 * 4 forms of a field of several lines over labels, made in a pseudo-random
 * order, seed 4, and 14 calls of each: the pen put down in it, or dragged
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
    open(2000, "i i W.");
    drag(115, 62, 133, 53, 300);
    drag(102, 51, 62, 85, 800);
    drag(145, 65, 0, 0, 100);
    key(10);
    drag(149, 47, 65, 61, 800);
    drag(119, 52, 0, 0, 100);
    drag(108, 62, 152, 72, 800);
    drag(104, 41, 64, 49, 800);
    drag(93, 42, 0, 0, 100);
    drag(85, 53, 115, 27, 500);
    key(10);
    drag(104, 53, 98, 44, 500);
    scrolled(2, winUp);
    drag(142, 47, 113, 85, 800);
    leave();
    open(2100, "longer than that gypsy Mmm gypsy longer than that gypsy");
    drag(11, 136, 33, 135, 300);
    drag(40, 134, 42, 132, 500);
    drag(21, 141, 0, 0, 100);
    drag(90, 142, 102, 143, 500);
    drag(18, 138, 27, 141, 300);
    drag(44, 142, 61, 142, 500);
    drag(34, 142, 0, 0, 100);
    key(8);
    drag(41, 137, 0, 0, 100);
    chosen(25, 8);
    drag(42, 142, 86, 124, 500);
    drag(14, 134, 0, 0, 100);
    key(46);
    drag(67, 143, 0, 0, 100);
    leave();
    open(2200, "W. longer than that Mmm");
    drag(54, 60, 38, 84, 500);
    drag(24, 43, 88, 59, 500);
    drag(106, 64, 17, 76, 300);
    drag(53, 66, 0, 0, 100);
    drag(30, 71, 30, 59, 300);
    key(77);
    drag(78, 57, 42, 70, 300);
    key(77);
    drag(97, 55, 24, 93, 800);
    drag(81, 51, 61, 54, 300);
    scrolled(2, winUp);
    drag(21, 75, 0, 0, 100);
    chosen(20, 9);
    chosen(29, 10);
    leave();
    open(2300, "words of a a longer than that words of");
    key(8);
    chosen(7, 3);
    drag(102, 72, 0, 0, 100);
    drag(141, 128, 0, 0, 100);
    drag(150, 95, 147, 138, 800);
    drag(80, 91, 64, 85, 800);
    drag(143, 95, 99, 95, 500);
    drag(97, 96, 110, 45, 800);
    drag(129, 115, 113, 90, 500);
    drag(44, 63, 0, 0, 100);
    drag(49, 102, 0, 0, 100);
    drag(85, 121, 0, 0, 100);
    key(8);
    drag(52, 77, 96, 72, 500);
    leave();
    probeEnd();
    return 0;
}
