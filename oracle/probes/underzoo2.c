/*
 * 5 forms of a field of several lines over labels, made in a pseudo-random
 * order, seed 2, and 14 calls of each: a key typed, the insertion point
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
    open(2000, "W. quay W. W. a longer than that Mmm");
    at(33);
    chosen(23, 10);
    key(10);
    take(28, 3);
    insert("Mmm");
    at(47);
    key(8);
    at(33);
    key(46);
    key(46);
    key(8);
    key(8);
    take(22, 11);
    chosen(29, 8);
    leave();
    open(2100, "gypsy words of W. a i");
    key(32);
    chosen(3, 7);
    chosen(2, 1);
    key(10);
    key(32);
    at(1);
    key(105);
    key(97);
    key(97);
    key(32);
    key(77);
    at(11);
    key(8);
    at(0);
    leave();
    open(2200, "Mmm some W. a some");
    key(97);
    key(77);
    key(105);
    key(8);
    at(14);
    key(8);
    chosen(2, 4);
    key(46);
    key(32);
    key(32);
    at(50);
    insert("quay");
    key(98);
    key(97);
    leave();
    open(2300, "words of quay i quay i some Mmm");
    key(105);
    key(32);
    take(1, 8);
    key(98);
    at(31);
    key(8);
    key(105);
    key(32);
    key(10);
    key(105);
    key(46);
    key(105);
    at(23);
    key(8);
    leave();
    open(2400, "a Mmm words of words of some a i");
    key(8);
    key(10);
    key(8);
    key(32);
    key(77);
    key(8);
    insert("Mmm");
    key(10);
    key(8);
    key(32);
    key(77);
    key(8);
    at(15);
    key(8);
    leave();
    probeEnd();
    return 0;
}
