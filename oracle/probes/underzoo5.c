/*
 * 5 forms of a field of several lines over labels, made in a pseudo-random
 * order, seed 5, and 14 calls of each: a key typed, the insertion point
 * set, text put in, taken out or selected. After each the insertion point,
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

    InsPtEnable(false);
    StrPrintF(name, "%d %s %d", step++, what, value);
    p = probeNumber(probeResult, FldGetInsPtPosition(field));
    *p++ = ' ';
    p = probeNumber(p, FldGetTextLength(field));
    *p++ = ' ';
    p = probeNumber(p, FldGetScrollPosition(field));
    *p = 0;
    probe("under", name, probeResult);
    picture(name);
    InsPtEnable(true);
}

static void key(UInt16 chr)
{
    EventType e;

    MemSet(&e, sizeof e, 0);
    e.eType = keyDownEvent;
    e.data.keyDown.chr = chr;
    FldHandleEvent(field, &e);
    told("key", chr);
}

static void at(UInt16 place)
{
    UInt16 length = FldGetTextLength(field);

    FldSetInsPtPosition(field, place < length ? place : length);
    told("at", place);
}

static __attribute__((unused)) void scrolled(UInt16 lines, WinDirectionType way)
{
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
    open(2000, "gypsy a gypsy Mmm i some quay");
    take(10, 3);
    key(8);
    key(10);
    at(52);
    scrolled(2, winUp);
    scrolled(2, winDown);
    key(32);
    at(52);
    at(30);
    at(11);
    key(rightArrowChr);
    key(97);
    key(8);
    key(10);
    leave();
    open(2100, "quay i a words of a");
    at(30);
    key(97);
    key(98);
    key(32);
    scrolled(1, winDown);
    chosen(26, 3);
    key(97);
    key(leftArrowChr);
    key(8);
    key(77);
    take(6, 3);
    take(23, 3);
    key(98);
    at(9);
    leave();
    open(2200, "W. i quay i longer than that i");
    key(leftArrowChr);
    at(17);
    at(47);
    take(22, 3);
    chosen(23, 6);
    key(downArrowChr);
    key(downArrowChr);
    key(8);
    at(59);
    key(leftArrowChr);
    key(98);
    key(98);
    at(39);
    key(leftArrowChr);
    leave();
    open(2300, "W. i words of");
    at(34);
    key(leftArrowChr);
    scrolled(1, winDown);
    key(98);
    take(36, 11);
    key(leftArrowChr);
    chosen(9, 3);
    scrolled(1, winDown);
    key(8);
    key(105);
    at(52);
    key(98);
    key(10);
    scrolled(2, winUp);
    leave();
    open(2400, "longer than that i a i");
    at(31);
    scrolled(1, winUp);
    key(77);
    at(18);
    key(leftArrowChr);
    scrolled(1, winUp);
    chosen(22, 6);
    scrolled(1, winUp);
    key(32);
    key(rightArrowChr);
    key(32);
    key(98);
    take(38, 10);
    key(rightArrowChr);
    leave();
    probeEnd();
    return 0;
}
