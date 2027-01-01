/*
 * 5 forms of a field of several lines over labels, made in a pseudo-random
 * order, seed 8, and 14 calls of each: a key typed, the insertion point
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
    open(2000, "gypsy words of longer than that W. gypsy a words of W. some longer than that gypsy a longer than that longer than that i W. quay Mmm a");
    at(48);
    key(upArrowChr);
    key(leftArrowChr);
    key(rightArrowChr);
    key(downArrowChr);
    key(downArrowChr);
    key(leftArrowChr);
    key(upArrowChr);
    key(downArrowChr);
    key(downArrowChr);
    key(32);
    key(downArrowChr);
    key(upArrowChr);
    key(leftArrowChr);
    leave();
    open(2100, "W. longer than that a words of gypsy some a quay Mmm words of i quay quay quay some longer than that gypsy some");
    scrolled(1, winUp);
    at(21);
    key(rightArrowChr);
    key(8);
    key(32);
    key(downArrowChr);
    key(rightArrowChr);
    at(24);
    key(8);
    key(8);
    key(rightArrowChr);
    key(8);
    key(upArrowChr);
    key(rightArrowChr);
    leave();
    open(2200, "quay W. i quay i words of gypsy longer than that quay Mmm i gypsy i Mmm Mmm W. quay quay Mmm gypsy longer than that W.");
    key(upArrowChr);
    key(downArrowChr);
    key(46);
    key(rightArrowChr);
    key(8);
    scrolled(1, winDown);
    key(leftArrowChr);
    key(rightArrowChr);
    key(leftArrowChr);
    key(downArrowChr);
    key(rightArrowChr);
    key(downArrowChr);
    key(downArrowChr);
    key(rightArrowChr);
    leave();
    open(2300, "words of W. words of quay Mmm a a i Mmm a Mmm words of words of W. gypsy words of i a quay");
    insert("words of");
    key(97);
    key(downArrowChr);
    at(35);
    scrolled(1, winDown);
    key(rightArrowChr);
    key(8);
    key(upArrowChr);
    key(8);
    key(8);
    chosen(20, 4);
    key(downArrowChr);
    at(8);
    key(upArrowChr);
    leave();
    open(2400, "a longer than that a Mmm words of quay W. some quay quay words of quay words of longer than that a gypsy longer than that");
    key(leftArrowChr);
    key(rightArrowChr);
    key(upArrowChr);
    at(59);
    key(upArrowChr);
    key(32);
    key(leftArrowChr);
    key(leftArrowChr);
    key(downArrowChr);
    key(downArrowChr);
    key(upArrowChr);
    key(leftArrowChr);
    key(leftArrowChr);
    key(leftArrowChr);
    leave();
    probeEnd();
    return 0;
}
