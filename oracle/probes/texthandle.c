/*
 * A field given a chunk of text by handle, as Memo Pad gives its edit
 * field a record: where the insertion point and selection are after
 * FldSetTextHandle, FldSetScrollPosition and the focus, what a key typed
 * does, the block after FldCompactText, and the handle taken back.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static FieldType *field(void)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1801));
}

static void state(const Char *when)
{
    FieldType *f = field();
    UInt16 first, last;
    Char *text = FldGetTextPtr(f);

    number("insertion", when, FldGetInsPtPosition(f));
    FldGetSelection(f, &first, &last);
    number("first", when, first);
    number("last", when, last);
    number("length", when, FldGetTextLength(f));
    number("block", when, FldGetTextAllocatedSize(f));
    probe("text", when, text ? text : "(nil)");
}

static void key(Char c)
{
    EventType e;

    MemSet(&e, sizeof e, 0);
    e.eType = keyDownEvent;
    e.data.keyDown.chr = c;
    FldHandleEvent(field(), &e);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    MemHandle h, back;
    Char *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    form = FrmInitForm(1800);
    FrmSetActiveForm(form);

    h = MemHandleNew(2);
    p = MemHandleLock(h);
    p[0] = 'H';
    p[1] = 0;
    MemHandleUnlock(h);
    FldSetTextHandle(field(), h);
    state("set");
    number("locks", "set", MemHandleLockCount(h));
    FldSetScrollPosition(field(), 0);
    state("scrolled");
    FrmDrawForm(form);
    state("drawn");
    FrmSetFocus(form, FrmGetObjectIndex(form, 1801));
    state("focused");
    key('i');
    key('!');
    state("typed");
    FldCompactText(field());
    state("compacted");
    number("size", "compacted", MemHandleSize(h));
    FldReleaseFocus(field());
    state("released");
    back = FldGetTextHandle(field());
    number("same", "handle", back == h);
    FldSetTextHandle(field(), 0);
    state("taken");
    number("locks", "taken", MemHandleLockCount(h));
    p = MemHandleLock(h);
    probe("chunk", "taken", p);
    MemHandleUnlock(h);
    MemHandleFree(h);

    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
