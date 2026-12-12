/*
 * FldRecalculateField, as the Network panel calls it after
 * FldSetTextHandle: on a field of four lines given long text by its
 * handle, not redrawn then redrawn; and on a field of one line given a
 * word. Each time what the field says of its text and its
 * lines, and the screen by its hash (picture.h). The form is in
 * fieldrecalc.rcp.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"
#include "picture.h"

static Boolean handler(EventType *e)
{
    return false;
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void named(Char *out, const Char *what, Int32 n)
{
    StrCopy(out, what);
    out += StrLen(out);
    *out++ = ' ';
    probeNumber(out, n);
}

static Char *field(Char *p, Int32 value)
{
    *p++ = ' ';
    return probeNumber(p, value);
}

/* An object's pointer, by name: the form's object of that id, or other. */
static Char *pointer(Char *p, UInt16 id, const void *object)
{
    FormType *form = FrmGetActiveForm();
    const void *ours = form ? FrmGetObjectPtr(form, FrmGetObjectIndex(form, id)) : 0;

    StrCopy(p, object == ours ? " its object" : " other");
    return p + StrLen(p);
}

/* A window by name: the active form's, nil, or other. */
static Char *window(Char *p, WinHandle w)
{
    FormType *form = FrmGetActiveForm();

    StrCopy(p, !w ? " nil" : form && w == FrmGetWindowHandle(form) ? " the form's" : " other");
    return p + StrLen(p);
}

/* An event as what its type says of it: its type, whether the pen is down
 * and where, and its data's fields, pointers by name. The bytes it does
 * not say are left as they were on the system's stack, which differs
 * between the ROMs, and are not recorded. */
static void describe(const EventType *e)
{
    Char *p = probeNumber(probeResult, e->eType);

    p = field(p, e->penDown);
    p = field(p, e->screenX);
    p = field(p, e->screenY);
    switch (e->eType) {
    case penDownEvent:
        p = field(p, e->tapCount);
        break;
    case penUpEvent:
        p = field(p, e->data.penUp.start.x);
        p = field(p, e->data.penUp.start.y);
        p = field(p, e->data.penUp.end.x);
        p = field(p, e->data.penUp.end.y);
        break;
    case ctlEnterEvent:
    case ctlExitEvent:
        p = field(p, e->tapCount);
        p = field(p, e->data.ctlEnter.controlID);
        p = pointer(p, e->data.ctlEnter.controlID, e->data.ctlEnter.pControl);
        break;
    case ctlSelectEvent:
        p = field(p, e->data.ctlSelect.controlID);
        p = pointer(p, e->data.ctlSelect.controlID, e->data.ctlSelect.pControl);
        p = field(p, e->data.ctlSelect.on);
        break;
    case ctlRepeatEvent:
        p = field(p, e->data.ctlRepeat.controlID);
        p = pointer(p, e->data.ctlRepeat.controlID, e->data.ctlRepeat.pControl);
        break;
    case lstEnterEvent:
        p = field(p, e->tapCount);
        p = field(p, e->data.lstEnter.listID);
        p = pointer(p, e->data.lstEnter.listID, e->data.lstEnter.pList);
        break;
    case lstSelectEvent:
        p = field(p, e->data.lstSelect.listID);
        p = pointer(p, e->data.lstSelect.listID, e->data.lstSelect.pList);
        p = field(p, e->data.lstSelect.selection);
        break;
    case frmLoadEvent:
    case frmOpenEvent:
    case frmTitleEnterEvent:
    case frmTitleSelectEvent:
        p = field(p, e->tapCount);
        p = field(p, e->data.frmLoad.formID);
        break;
    case keyDownEvent:
        p = field(p, e->data.keyDown.chr);
        p = field(p, e->data.keyDown.keyCode);
        p = field(p, e->data.keyDown.modifiers);
        break;
    case fldEnterEvent:
    case fldChangedEvent:
        p = field(p, e->data.fldEnter.fieldID);
        p = pointer(p, e->data.fldEnter.fieldID, e->data.fldEnter.pField);
        break;
    case winEnterEvent:
    case winExitEvent:
        p = window(p, e->data.winEnter.enterWindow);
        p = window(p, e->data.winEnter.exitWindow);
        break;
    default:
        *p++ = ' ';
        probeHex(p, (const UInt8 *)&e->data, 16);
    }
}

static FormType *form;

static FieldType *fieldOf(UInt16 id)
{
    return (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

/* A picture, the insertion point off for it and back after. */
static void drawn(const Char *name)
{
    Boolean on = InsPtEnabled();

    InsPtEnable(false);
    picture(name);
    InsPtEnable(on);
}

/* What a field says of its text. */
static void state(const Char *name, UInt16 id)
{
    FieldType *f = fieldOf(id);
    const Char *text = FldGetTextPtr(f);
    UInt16 first, last;
    Char *p;

    probe("text", name, text ? text : "(nil)");
    FldGetSelection(f, &first, &last);
    p = probeNumber(probeResult, FldGetTextLength(f));
    p = field(p, FldGetInsPtPosition(f));
    p = field(p, first);
    p = field(p, last);
    p = field(p, FldDirty(f));
    p = field(p, FldGetMaxChars(f));
    p = field(p, EvtEventAvail());
    probe("length insertion selection dirty max waiting", name, probeResult);
}

static void lines(const Char *name, UInt16 id)
{
    FieldType *f = fieldOf(id);
    UInt16 scroll, text, shown;
    Char *p;

    FldGetScrollValues(f, &scroll, &text, &shown);
    p = probeNumber(probeResult, FldGetVisibleLines(f));
    p = field(p, FldGetNumberOfBlankLines(f));
    p = field(p, FldGetTextHeight(f));
    p = field(p, FldGetScrollPosition(f));
    p = field(p, FldScrollable(f, winUp));
    p = field(p, FldScrollable(f, winDown));
    p = field(p, scroll);
    p = field(p, text);
    p = field(p, shown);
    p = field(p, EvtEventAvail());
    probe("visible blank height scroll up down values waiting", name, probeResult);
}

/* Takes events until a nil one, dispatching them. */
static void events(const Char *name)
{
    EventType e;
    Char args[48];
    Int16 n = 0, i;

    for (i = 0; i < 40; i++) {
        MemSet(&e, sizeof e, 0xAA);
        EvtGetEvent(&e, 0);
        if (e.eType == nilEvent)
            break;
        named(args, name, n++);
        describe(&e);
        probe("event", args, probeResult);
        if (e.eType == frmLoadEvent) {
            form = FrmInitForm(e.data.frmLoad.formID);
            FrmSetActiveForm(form);
            FrmSetEventHandler(form, handler);
        } else if (e.eType == frmOpenEvent) {
            FrmDrawForm(FrmGetActiveForm());
        } else {
            number("dispatched", args, FrmDispatchEvent(&e));
        }
    }
}

static MemHandle text(const Char *s)
{
    MemHandle h = MemHandleNew(StrLen(s) + 1);

    StrCopy(MemHandleLock(h), s);
    MemHandleUnlock(h);
    return h;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FieldType *one, *four;
    static const Char longText[] =
        "The quick brown fox jumps over the lazy dog. Pack my box with five dozen liquor jugs, and then some more words.";
    MemHandle h;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    FrmGotoForm(1300);
    events("open");
    one = fieldOf(1301);
    four = fieldOf(1302);

    probeNote("handle");
    h = text(longText);
    FldSetTextHandle(four, h);
    state("set", 1302);
    lines("set", 1302);
    drawn("set");
    FldRecalculateField(four, false);
    state("not redrawn", 1302);
    lines("not redrawn", 1302);
    drawn("not redrawn");
    FldRecalculateField(four, true);
    state("redrawn", 1302);
    lines("redrawn", 1302);
    drawn("redrawn");

    probeNote("one line");
    FldSetTextHandle(one, text("Aimnet"));
    FldRecalculateField(one, true);
    state("one line", 1301);
    drawn("one line");

    FrmCloseAllForms();
    probeEnd();
    return 0;
}
