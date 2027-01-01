/*
 * 5 forms of a field of several lines over labels, made in a pseudo-random
 * order, seed 4, and 14 calls of each: a key typed, the insertion point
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
    open(2000, "i i W.");
    key(8);
    take(27, 10);
    at(27);
    chosen(10, 4);
    at(16);
    key(105);
    key(46);
    key(8);
    key(rightArrowChr);
    at(9);
    key(8);
    key(98);
    key(8);
    chosen(17, 3);
    leave();
    open(2100, "some quay some longer than that a");
    at(50);
    at(18);
    scrolled(1, winDown);
    key(8);
    take(13, 2);
    key(97);
    key(77);
    scrolled(2, winUp);
    scrolled(1, winDown);
    scrolled(1, winDown);
    key(105);
    key(leftArrowChr);
    take(12, 8);
    key(8);
    leave();
    open(2200, "quay Mmm W. gypsy i quay Mmm longer than that");
    key(32);
    key(8);
    key(98);
    scrolled(1, winDown);
    key(77);
    chosen(36, 8);
    insert("Mmm");
    key(8);
    key(32);
    key(97);
    scrolled(1, winUp);
    insert("Mmm");
    key(8);
    key(upArrowChr);
    leave();
    open(2300, "longer than that words of gypsy i longer than that Mmm words of W.");
    key(10);
    key(77);
    key(10);
    key(leftArrowChr);
    key(8);
    key(upArrowChr);
    key(97);
    at(7);
    key(upArrowChr);
    key(rightArrowChr);
    key(upArrowChr);
    key(downArrowChr);
    take(18, 6);
    key(8);
    leave();
    open(2400, "i some some W.");
    key(10);
    key(77);
    key(46);
    scrolled(1, winUp);
    key(46);
    key(8);
    scrolled(2, winDown);
    insert("gypsy");
    key(downArrowChr);
    at(23);
    key(8);
    at(34);
    key(rightArrowChr);
    insert("W.");
    leave();
    probeEnd();
    return 0;
}
