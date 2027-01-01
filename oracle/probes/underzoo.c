/*
 * 5 forms of a field of several lines over labels, made in a pseudo-random
 * order, seed 1, and 14 calls of each: a key typed, the insertion point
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
    key(8);
    take(35, 11);
    key(77);
    at(46);
    take(18, 2);
    at(21);
    chosen(32, 7);
    key(8);
    take(12, 5);
    key(46);
    take(32, 7);
    at(54);
    key(46);
    key(98);
    leave();
    open(2100, "W. gypsy Mmm some longer than that quay W.");
    key(98);
    key(8);
    take(22, 7);
    key(97);
    key(8);
    key(8);
    at(50);
    at(21);
    key(8);
    at(1);
    insert("gypsy");
    at(11);
    key(8);
    at(11);
    leave();
    open(2200, "words of i W. gypsy Mmm");
    take(1, 4);
    key(98);
    key(97);
    at(10);
    key(8);
    at(32);
    at(27);
    key(8);
    take(14, 11);
    insert("W.");
    key(8);
    key(97);
    key(8);
    at(36);
    leave();
    open(2300, "quay Mmm i");
    key(77);
    key(10);
    insert("a");
    key(98);
    key(32);
    at(6);
    take(24, 9);
    key(46);
    insert("W.");
    key(105);
    at(2);
    key(77);
    key(77);
    chosen(34, 4);
    leave();
    open(2400, "some words of Mmm");
    key(97);
    key(32);
    insert("Mmm");
    key(105);
    key(8);
    key(32);
    key(105);
    key(8);
    chosen(24, 9);
    chosen(18, 9);
    key(46);
    key(105);
    key(10);
    key(97);
    leave();
    probeEnd();
    return 0;
}
