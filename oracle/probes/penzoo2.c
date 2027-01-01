/*
 * 4 forms of a field of several lines over labels, made in a pseudo-random
 * order, seed 2, and 14 calls of each: the pen put down in it, or dragged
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
    open(2000, "W. a longer than that Mmm W. quay quay");
    drag(77, 138, 37, 135, 500);
    drag(56, 125, 0, 0, 100);
    drag(40, 141, 81, 142, 500);
    drag(79, 139, 0, 0, 100);
    chosen(29, 6);
    drag(69, 145, 0, 0, 100);
    key(46);
    drag(65, 124, 58, 120, 800);
    drag(72, 140, 56, 129, 800);
    scrolled(2, winDown);
    drag(69, 123, 79, 142, 800);
    drag(79, 114, 0, 0, 100);
    key(8);
    scrolled(1, winUp);
    leave();
    open(2100, "quay words of i");
    drag(137, 28, 84, 35, 800);
    key(97);
    chosen(16, 7);
    scrolled(2, winUp);
    drag(69, 29, 86, 20, 800);
    drag(112, 35, 0, 0, 100);
    drag(95, 30, 0, 0, 100);
    scrolled(1, winDown);
    drag(119, 38, 10, 39, 300);
    drag(26, 32, 0, 0, 100);
    drag(45, 30, 49, 29, 300);
    drag(20, 31, 0, 0, 100);
    drag(125, 29, 70, 29, 800);
    key(8);
    leave();
    open(2200, "longer than that quay some");
    drag(84, 142, 0, 0, 100);
    drag(106, 111, 102, 66, 500);
    drag(82, 103, 88, 66, 300);
    drag(150, 126, 122, 90, 800);
    drag(69, 100, 66, 111, 800);
    drag(97, 126, 87, 78, 500);
    key(46);
    drag(113, 114, 78, 56, 800);
    scrolled(1, winDown);
    drag(82, 67, 142, 124, 800);
    key(46);
    drag(114, 122, 81, 111, 800);
    scrolled(1, winDown);
    chosen(31, 11);
    leave();
    open(2300, "gypsy Mmm quay a longer than that longer than that");
    key(97);
    key(8);
    drag(89, 93, 0, 0, 100);
    drag(90, 90, 40, 89, 500);
    key(98);
    key(46);
    drag(110, 87, 125, 93, 300);
    key(8);
    scrolled(2, winUp);
    drag(119, 85, 0, 0, 100);
    drag(125, 88, 115, 82, 800);
    key(46);
    drag(62, 83, 0, 0, 100);
    drag(91, 85, 127, 91, 300);
    leave();
    probeEnd();
    return 0;
}
