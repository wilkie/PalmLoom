/*
 * 5 forms of a field of several lines over labels, made in a pseudo-random
 * order, seed 3, and 14 calls of each: a key typed, the insertion point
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
    open(2000, "Mmm Mmm longer than that a quay words of some a");
    key(8);
    key(32);
    at(27);
    insert("i");
    key(8);
    key(8);
    take(24, 10);
    key(98);
    at(14);
    chosen(21, 11);
    chosen(1, 5);
    at(42);
    at(10);
    at(55);
    leave();
    open(2100, "W. some gypsy");
    key(8);
    key(32);
    key(97);
    take(21, 6);
    key(77);
    chosen(24, 7);
    key(8);
    take(33, 7);
    at(55);
    at(43);
    key(8);
    key(32);
    key(8);
    at(46);
    leave();
    open(2200, "quay a quay quay");
    take(38, 5);
    key(98);
    key(97);
    at(43);
    at(8);
    key(32);
    at(51);
    key(32);
    key(77);
    at(27);
    at(44);
    key(105);
    at(20);
    key(32);
    leave();
    open(2300, "longer than that W. i");
    key(8);
    key(32);
    take(4, 10);
    key(105);
    insert("gypsy");
    key(97);
    chosen(32, 4);
    chosen(27, 10);
    key(97);
    key(8);
    at(7);
    key(32);
    key(97);
    key(8);
    leave();
    open(2400, "some words of longer than that");
    key(105);
    key(8);
    key(8);
    key(8);
    key(77);
    key(105);
    key(98);
    at(24);
    at(19);
    key(32);
    key(10);
    key(8);
    key(77);
    key(8);
    leave();
    probeEnd();
    return 0;
}
