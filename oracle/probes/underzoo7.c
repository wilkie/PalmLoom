/*
 * 5 forms of a field of several lines over labels, made in a pseudo-random
 * order, seed 7, and 14 calls of each: a key typed, the insertion point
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
    open(2000, "a words of gypsy quay words of W. words of some gypsy longer than that W. Mmm quay longer than that longer than that quay i gypsy a gypsy words of");
    key(leftArrowChr);
    key(rightArrowChr);
    key(rightArrowChr);
    key(upArrowChr);
    key(8);
    key(rightArrowChr);
    at(48);
    key(downArrowChr);
    key(rightArrowChr);
    key(105);
    key(leftArrowChr);
    key(leftArrowChr);
    key(rightArrowChr);
    key(rightArrowChr);
    leave();
    open(2100, "Mmm gypsy a words of a a gypsy gypsy some longer than that a i i some a Mmm W. quay quay a W. some");
    key(rightArrowChr);
    key(rightArrowChr);
    key(upArrowChr);
    key(rightArrowChr);
    key(32);
    key(32);
    key(downArrowChr);
    key(8);
    key(upArrowChr);
    key(8);
    key(77);
    key(upArrowChr);
    key(upArrowChr);
    key(32);
    leave();
    open(2200, "gypsy gypsy gypsy Mmm gypsy gypsy W. longer than that quay some some i longer than that i gypsy quay longer than that quay quay words of gypsy words of");
    chosen(30, 4);
    key(downArrowChr);
    key(upArrowChr);
    key(leftArrowChr);
    key(105);
    key(downArrowChr);
    key(downArrowChr);
    key(leftArrowChr);
    key(98);
    key(rightArrowChr);
    key(77);
    at(8);
    key(77);
    key(rightArrowChr);
    leave();
    open(2300, "some a a a longer than that words of W. some quay W. W. W. longer than that words of W. some gypsy gypsy");
    key(upArrowChr);
    key(8);
    key(rightArrowChr);
    key(upArrowChr);
    key(46);
    key(downArrowChr);
    key(rightArrowChr);
    key(rightArrowChr);
    key(downArrowChr);
    key(leftArrowChr);
    key(downArrowChr);
    key(downArrowChr);
    key(upArrowChr);
    key(rightArrowChr);
    leave();
    open(2400, "W. i W. words of words of gypsy words of words of i i some a i a Mmm i Mmm a W.");
    key(rightArrowChr);
    key(upArrowChr);
    key(upArrowChr);
    at(27);
    key(32);
    key(105);
    key(upArrowChr);
    key(downArrowChr);
    key(32);
    key(8);
    key(upArrowChr);
    key(rightArrowChr);
    key(downArrowChr);
    key(32);
    leave();
    probeEnd();
    return 0;
}
