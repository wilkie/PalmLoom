/*
 * Scroll bars under the pen: the bar where Memo Pad's edit view has one,
 * value 5 of 0 to 20, a page 10, the pen put down on each of its parts and
 * lifted, and every event that comes of it, each dispatched as a program
 * dispatches it; after each, the bar's value by SclGetScrollBar, and the
 * screen by its hash (picture.h). As `taps`: the pen is the host's, and
 * events are taken two ticks apart until twenty nil events have come
 * after it is lifted. A repeat's time is not recorded: whether it is the
 * tick the enter event was taken or the next differs between the ROMs.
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
    case sclEnterEvent:
        p = field(p, e->data.sclEnter.scrollBarID);
        p = pointer(p, e->data.sclEnter.scrollBarID, e->data.sclEnter.pScrollBar);
        break;
    case sclExitEvent:
        p = field(p, e->data.sclExit.scrollBarID);
        p = pointer(p, e->data.sclExit.scrollBarID, e->data.sclExit.pScrollBar);
        p = field(p, e->data.sclExit.value);
        p = field(p, e->data.sclExit.newValue);
        break;
    case sclRepeatEvent:
        p = field(p, e->data.sclRepeat.scrollBarID);
        p = pointer(p, e->data.sclRepeat.scrollBarID, e->data.sclRepeat.pScrollBar);
        p = field(p, e->data.sclRepeat.value);
        p = field(p, e->data.sclRepeat.newValue);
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

/* Takes events until the pen is up and twenty nil events have come,
 * recording the rest and dispatching them. */
static void events(const Char *name)
{
    EventType e;
    Char args[48];
    Int16 n = 0, quiet = 0, i;
    Int16 x, y;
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
        if (e.eType == frmLoadEvent) {
            FormType *form = FrmInitForm(e.data.frmLoad.formID);
            FrmSetActiveForm(form);
            FrmSetEventHandler(form, handler);
        } else if (e.eType == frmOpenEvent) {
            FrmDrawForm(FrmGetActiveForm());
        } else {
            number("dispatched", args, FrmDispatchEvent(&e));
        }
    }
    number("events", name, n);
}

static ScrollBarType *bar(void)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1901));
}

static void tap(const Char *name, Int16 x, Int16 y, Int16 ms)
{
    Char args[32];
    Char *p;
    Int16 value, min, max, page;

    probeNote(name);
    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    probeNumber(p, y);
    probeNumber(probeResult, ms);
    probe("pen", args, probeResult);
    events(name);
    picture(name);
    SclGetScrollBar(bar(), &value, &min, &max, &page);
    p = probeNumber(probeResult, value);
    p = field(p, min);
    p = field(p, max);
    field(p, page);
    probe("bar", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("open");
    FrmGotoForm(1900);
    events("open");
    SclSetScrollBar(bar(), 5, 0, 20, 10);
    picture("open");

    tap("down", 156, 134, 200);
    tap("up", 156, 22, 200);
    tap("down held", 156, 134, 1020);
    tap("page up", 156, 40, 200);
    tap("page down", 156, 110, 200);
    tap("page up held", 156, 40, 1020);
    tap("up at the top", 156, 22, 200);
    tap("car", 156, 30, 200);
    tap("beside", 140, 22, 200);
    probeEnd();
    return 0;
}
