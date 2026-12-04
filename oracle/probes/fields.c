/*
 * Fields: text put in, selected, deleted and limited; a field's font, its
 * lines wrapped and scrolled; focus, and keys typed into the focused
 * field; and a tap that puts the insertion point. Each screen by its hash
 * (picture.h), the insertion point turned off for it, since whether it is
 * showing is the time's: where it is is recorded instead. The form is in
 * fields.rcp.
 *
 * * `empty`: a field before anything is put in it.
 * * `insert`: FldInsert, FldSetSelection, FldDelete, FldSetInsPtPosition,
 *   the character limit, FldSetFont, FldDirty.
 * * `read only`: FldSetTextPtr on a field that cannot be edited.
 * * `lines`: text that wraps in a field of four lines, scrolled.
 * * `focus`: FrmSetFocus, the insertion point, and keys typed.
 * * `tap`: the pen on the field of four lines.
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

/* Takes events until the pen is up and twenty nil events have come. */
static void penEvents(const Char *name)
{
    EventType e;
    Char args[48];
    Int16 n = 0, quiet = 0, i, x, y;
    Boolean down;

    for (i = 0; i < 400 && quiet < 20; i++) {
        MemSet(&e, sizeof e, 0xAA);
        EvtGetEvent(&e, 2);
        EvtGetPen(&x, &y, &down);
        if (e.eType == nilEvent) {
            if (!down)
                quiet++;
            continue;
        }
        quiet = 0;
        named(args, name, n++);
        describe(&e);
        probe("event", args, probeResult);
        number("dispatched", args, FrmDispatchEvent(&e));
    }
}

static void insertion(const Char *name)
{
    Int16 x, y;
    Char *p;

    InsPtGetLocation(&x, &y);
    p = probeNumber(probeResult, InsPtEnabled());
    p = field(p, x);
    p = field(p, y);
    p = field(p, InsPtGetHeight());
    p = field(p, FrmGetFocus(form));
    probe("insertion point enabled x y height focus", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FieldType *one, *four, *fixed;
    static const Char longText[] =
        "The quick brown fox jumps over the lazy dog. Pack my box with five dozen liquor jugs, and then some more words.";
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("empty");
    FrmGotoForm(1300);
    events("open");
    one = fieldOf(1301);
    four = fieldOf(1302);
    fixed = fieldOf(1303);
    state("empty", 1301);
    number("handle", "empty", FldGetTextHandle(one) != 0);
    number("font", "empty", FldGetFont(one));
    insertion("empty");
    drawn("empty");

    probeNote("insert");
    number("inserted", "Hello", FldInsert(one, "Hello", 5));
    state("Hello", 1301);
    number("handle", "Hello", FldGetTextHandle(one) != 0);
    number("allocated", "Hello", FldGetTextAllocatedSize(one));
    drawn("Hello");
    FldSetSelection(one, 1, 3);
    state("selected", 1301);
    drawn("selected");
    number("inserted", "XY over the selection", FldInsert(one, "XY", 2));
    state("XY", 1301);
    drawn("XY");
    FldDelete(one, 0, 2);
    state("deleted", 1301);
    FldSetInsPtPosition(one, 2);
    number("inserted", "-- at 2", FldInsert(one, "--", 2));
    state("dashes", 1301);
    number("inserted", "past the limit", FldInsert(one, "0123456789012345678", 19));
    state("past the limit", 1301);
    drawn("past the limit");
    FldSetDirty(one, false);
    state("not dirty", 1301);
    FldSetFont(one, boldFont);
    number("font", "bold", FldGetFont(one));
    number("waiting", "bold", EvtEventAvail());
    drawn("bold");
    FldSetFont(one, stdFont);
    state("font set", 1301);

    probeNote("read only");
    FldSetTextPtr(fixed, "Read only text");
    state("set", 1303);
    drawn("set, not drawn");
    FldDrawField(fixed);
    drawn("drawn");
    number("inserted", "into it", FldInsert(fixed, "x", 1));
    state("inserted into", 1303);

    probeNote("lines");
    lines("empty", 1302);
    number("inserted", "long", FldInsert(four, longText, StrLen(longText)));
    state("long", 1302);
    lines("long", 1302);
    for (i = 0; i < 4; i++) {
        Char args[16];
        named(args, "wrap at", i * 20);
        number("FldWordWrap", args, FldWordWrap(longText + i * 20, 100));
    }
    number("FldCalcFieldHeight", "long 100", FldCalcFieldHeight(longText, 100));
    drawn("long");
    FldScrollField(four, 1, winDown);
    lines("scrolled down", 1302);
    drawn("scrolled down");
    FldScrollField(four, 1, winUp);
    lines("scrolled up", 1302);
    FldEraseField(four);
    number("waiting", "erased", EvtEventAvail());
    drawn("erased");
    FldDrawField(four);
    number("waiting", "drawn again", EvtEventAvail());
    drawn("drawn again");

    probeNote("focus");
    FrmSetFocus(form, FrmGetObjectIndex(form, 1301));
    insertion("focused");
    state("focused", 1301);
    drawn("focused");
    EvtEnqueueKey('a', 0, 0);
    EvtEnqueueKey('b', 0, 0);
    EvtEnqueueKey(chrBackspace, 0, 0);
    EvtEnqueueKey(chrLeftArrow, 0, 0);
    EvtEnqueueKey('c', 0, 0);
    events("typed");
    state("typed", 1301);
    insertion("typed");
    drawn("typed");
    FrmSetFocus(form, noFocus);
    insertion("no focus");
    drawn("no focus");

    probeNote("tap");
    probe("pen", "tap 30 58", "200");
    penEvents("tap");
    insertion("tapped");
    state("tapped", 1302);
    drawn("tapped");

    probeEnd();
    return 0;
}
