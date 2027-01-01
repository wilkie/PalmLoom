/*
 * 4 forms of a field of several lines over labels, made in a pseudo-random
 * order, seed 3, and 14 calls of each: the pen put down in it, or dragged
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
    open(2000, "some a longer than that");
    drag(64, 147, 136, 147, 500);
    drag(137, 143, 0, 0, 100);
    drag(75, 145, 0, 0, 100);
    drag(83, 146, 0, 0, 100);
    drag(146, 142, 32, 141, 800);
    key(77);
    key(10);
    drag(146, 146, 0, 0, 100);
    drag(44, 148, 0, 0, 100);
    drag(58, 147, 0, 0, 100);
    scrolled(2, winDown);
    drag(46, 138, 148, 147, 300);
    drag(133, 138, 130, 157, 500);
    scrolled(1, winUp);
    leave();
    open(2100, "quay some Mmm quay some Mmm a");
    drag(118, 152, 73, 131, 500);
    drag(127, 107, 0, 0, 100);
    key(46);
    drag(112, 79, 117, 74, 500);
    drag(95, 110, 0, 0, 100);
    drag(113, 112, 0, 0, 100);
    drag(83, 95, 71, 119, 500);
    drag(85, 85, 129, 75, 800);
    key(77);
    drag(101, 100, 114, 64, 800);
    drag(120, 84, 44, 148, 500);
    drag(65, 128, 0, 0, 100);
    key(8);
    scrolled(1, winUp);
    leave();
    open(2200, "longer than that W. i");
    drag(98, 73, 0, 0, 100);
    scrolled(1, winDown);
    drag(73, 49, 13, 109, 500);
    drag(23, 45, 0, 0, 100);
    drag(41, 65, 133, 36, 800);
    drag(116, 50, 0, 0, 100);
    chosen(39, 2);
    drag(43, 76, 143, 105, 300);
    drag(67, 69, 36, 112, 300);
    drag(72, 79, 37, 44, 800);
    scrolled(1, winUp);
    key(8);
    drag(74, 78, 139, 110, 500);
    drag(11, 51, 37, 36, 500);
    leave();
    open(2300, "i words of Mmm gypsy Mmm a some");
    chosen(20, 6);
    chosen(35, 5);
    drag(127, 63, 138, 80, 800);
    drag(145, 62, 153, 56, 300);
    key(8);
    drag(20, 89, 26, 105, 300);
    scrolled(1, winDown);
    scrolled(1, winUp);
    scrolled(1, winDown);
    scrolled(2, winDown);
    drag(85, 61, 0, 0, 100);
    drag(139, 89, 64, 62, 300);
    chosen(35, 1);
    drag(92, 92, 0, 0, 100);
    leave();
    probeEnd();
    return 0;
}
