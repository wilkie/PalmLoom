/*
 * The insertion point put past a field's text's end by
 * FldSetInsertionPoint, and the field used: a letter typed, a backspace,
 * the field drawn. Each: what is answered, the text's length, its bytes,
 * the insertion point, the selection, and a picture. FldInsert there is
 * left out: the device never returns from it. The form is in fldpast.rcp.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static FieldType *f;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void begin(UInt16 at)
{
    UInt16 length = FldGetTextLength(f);

    if (length)
        FldDelete(f, 0, length);
    FldInsert(f, "one two", 7);
    FldSetInsertionPoint(f, at);
}

static void state(const Char *name)
{
    UInt16 start, end, i, length = FldGetTextLength(f);
    const UInt8 *text = (const UInt8 *) FldGetTextPtr(f);
    Char *p = probeResult;

    number("length", name, length);
    number("insertion", name, FldGetInsPtPosition(f));
    FldGetSelection(f, &start, &end);
    number("selection start", name, start);
    number("selection end", name, end);
    for (i = 0; i < 8; i++) {
        p = probeNumber(p, text[i]);
        *p++ = ' ';
    }
    *p = 0;
    probe("bytes", name, probeResult);
    number("text", name, StrLen((const Char *) text));
    InsPtEnable(false);
    picture(name);
    InsPtEnable(true);
}

static Boolean key(UInt16 chr)
{
    EventType e;

    MemSet(&e, sizeof e, 0);
    e.eType = keyDownEvent;
    e.data.keyDown.chr = chr;
    return FldHandleEvent(f, &e);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    form = FrmInitForm(1760);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    f = (FieldType *) FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1761));
    FrmSetFocus(form, FrmGetObjectIndex(form, 1761));

    begin(7);
    number("typed", "at the end", key('x'));
    state("at the end");
    begin(8);
    state("one past");
    number("typed", "one past", key('x'));
    state("one past, typed");
    begin(10);
    number("backspace", "three past", key(backspaceChr));
    state("three past, backspace");
    begin(10);
    FldDrawField(f);
    state("three past, drawn");
    number("typed", "three past", key('x'));
    state("three past, typed");

    FrmSetFocus(form, noFocus);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
