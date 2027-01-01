/*
 * 5 forms of a field of several lines over labels, made in a pseudo-random
 * order, seed 6, and 14 calls of each: a key typed, the insertion point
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
    open(2000, "i words of some gypsy quay longer than that gypsy W.");
    scrolled(2, winUp);
    at(15);
    scrolled(1, winDown);
    at(37);
    key(105);
    key(downArrowChr);
    key(32);
    at(46);
    key(8);
    insert("longer than that");
    key(8);
    key(32);
    key(upArrowChr);
    key(8);
    leave();
    open(2100, "some W. words of");
    key(8);
    scrolled(1, winUp);
    key(8);
    key(rightArrowChr);
    at(59);
    key(leftArrowChr);
    take(26, 10);
    key(leftArrowChr);
    scrolled(1, winDown);
    key(downArrowChr);
    insert("longer than that");
    at(40);
    chosen(20, 6);
    key(98);
    leave();
    open(2200, "words of words of some longer than that longer than that words of some W.");
    key(105);
    key(32);
    chosen(31, 1);
    key(32);
    chosen(30, 8);
    chosen(35, 5);
    key(upArrowChr);
    at(23);
    at(23);
    key(105);
    key(leftArrowChr);
    key(8);
    key(8);
    key(rightArrowChr);
    leave();
    open(2300, "a W. Mmm gypsy gypsy a Mmm a");
    at(15);
    key(upArrowChr);
    scrolled(1, winUp);
    at(54);
    insert("W.");
    chosen(0, 7);
    key(downArrowChr);
    key(8);
    key(leftArrowChr);
    key(8);
    key(77);
    key(77);
    insert("words of");
    key(97);
    leave();
    open(2400, "W. quay W. words of some");
    at(23);
    key(32);
    key(10);
    at(27);
    key(10);
    key(97);
    key(10);
    key(46);
    key(46);
    key(8);
    key(32);
    key(8);
    key(77);
    take(34, 3);
    leave();
    probeEnd();
    return 0;
}
