/*
 * Popups: a popup trigger tapped and an item of its list chosen, or none;
 * and LstPopupList called. The list waits for the pen inside a call, so
 * the probe asks the host beforehand for the picture of it and for the
 * tap into it (oracle/host/record.lua): "pen", "tap X Y after D", "MS",
 * and "picture", NAME, "D". Then every event that comes, as in taps.c,
 * and the screen after. The form is in popups.rcp.
 *
 * * `pick`: the trigger, and "Blue" chosen.
 * * `away`: the trigger, and the pen put down away from the list.
 * * `direct`: LstPopupList, "Red" chosen.
 * * `direct away`: LstPopupList, and the pen away from it.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"
#define PICTURE_LATER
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

    /* A popup's event is its type and its data: the rest is as the
     * system's stack left it, which differs between the ROMs. */
    if (e->eType == popSelectEvent) {
        p = field(p, e->data.popSelect.controlID);
        p = pointer(p, e->data.popSelect.controlID, e->data.popSelect.controlP);
        p = field(p, e->data.popSelect.listID);
        p = pointer(p, e->data.popSelect.listID, e->data.popSelect.listP);
        p = field(p, e->data.popSelect.selection);
        field(p, e->data.popSelect.priorSelection);
        return;
    }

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
    case popSelectEvent:
        p = field(p, e->data.popSelect.controlID);
        p = pointer(p, e->data.popSelect.controlID, e->data.popSelect.controlP);
        p = field(p, e->data.popSelect.listID);
        p = pointer(p, e->data.popSelect.listID, e->data.popSelect.listP);
        p = field(p, e->data.popSelect.selection);
        p = field(p, e->data.popSelect.priorSelection);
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

static void ask(Int16 x, Int16 y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    if (after) {
        StrCopy(p, " after ");
        probeNumber(p + 7, after);
    }
    probeNumber(probeResult, 200);
    probe("pen", args, probeResult);
}

static ListType *theList(void)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1602));
}

static void after(const Char *name)
{
    FormType *form = FrmGetActiveForm();
    ControlType *trigger = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1601));

    picture(name);
    probe("label", name, CtlGetLabel(trigger));
    number("selection", name, LstGetSelection(theList()));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("open");
    FrmGotoForm(1600);
    events("open");
    after("open");

    probeNote("pick");
    ask(50, 26, 0);
    pictureLater("popped", 800);
    ask(60, 42, 1500);
    events("pick");
    after("pick");

    probeNote("away");
    ask(50, 26, 0);
    pictureLater("popped again", 800);
    ask(120, 140, 1500);
    events("away");
    after("away");

    probeNote("direct");
    pictureLater("listed", 300);
    ask(60, 24, 600);
    number("LstPopupList", "Red", LstPopupList(theList()));
    events("direct");
    after("direct");

    probeNote("direct away");
    pictureLater("listed again", 300);
    ask(150, 150, 600);
    number("LstPopupList", "away", LstPopupList(theList()));
    events("direct away");
    after("direct away");

    probeEnd();
    return 0;
}
