/*
 * A scroll bar's arrow or track pressed and the pen moved from it: the bar
 * of `scrollpen`, value 0 to 100, a page 10, strokes the host draws
 * (oracle/host/record.lua), each at an even speed. Every event is taken
 * and dispatched as a program does; of the repeats, how many there were
 * and the last one's value, the pen off the part, where it goes off it,
 * well before the next is due.
 *
 * * `off`: down on the arrow and off it to the left: the bar stops.
 * * `near`: off it by ten pixels: it goes on.
 * * `back`: off it and back on.
 * * `ahead`: down in the track below the car, then further down: the car
 *   follows, a page at a time, to where the pen is.
 * * `behind`: the same, the pen drawn up over the car: it stops.
 * * `beside`: down in the track and off it to the left.
 * * `wobble`: the car taken, and the pen a row down from there: as if it
 *   had not moved.
 * * `moved`: five rows down: the car goes to the third, and the last two
 *   are nothing again.
 * * `limit`: the arrow a line before the last value, held.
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
    Int16 n = 0, quiet = 0, i, repeats = 0, last = -1;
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
        if (e.eType == sclExitEvent) {
            named(args, name, n++);
            describe(&e);
            probe("exit", args, probeResult);
            number("dispatched", args, FrmDispatchEvent(&e));
            continue;
        }
        if (e.eType == penMoveEvent || e.eType == sclRepeatEvent) {
            if (e.eType == sclRepeatEvent) {
                repeats++;
                last = e.data.sclRepeat.newValue;
            }
            FrmDispatchEvent(&e);
            continue;
        }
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
    number("repeats", name, repeats);
    number("last", name, last);
}

static ScrollBarType *bar(void)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1901));
}

static void drag(const Char *name, const Char *points, Int16 ms)
{
    Char args[64];
    Char *p;
    Int16 value, min, max, page;

    probeNote(name);
    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after 100");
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
    picture("open");

    SclSetScrollBar(bar(), 0, 0, 100, 10);
    drag("off", "156,135 156,135 110,135 110,135 110,135", 2000);
    drag("near", "156,135 146,135 146,135 146,135", 1000);
    drag("back", "156,135 156,135 110,135 110,135 156,135 156,135", 2500);
    SclSetScrollBar(bar(), 0, 0, 100, 10);
    drag("ahead", "156,50 156,110 156,110 156,110", 2500);
    SclSetScrollBar(bar(), 30, 0, 100, 10);
    drag("behind", "156,120 156,30 156,30 156,30", 600);
    SclSetScrollBar(bar(), 0, 0, 100, 10);
    drag("beside", "156,130 156,130 100,130 100,130 100,130", 1230);
    SclSetScrollBar(bar(), 50, 0, 100, 10);
    drag("wobble", "156,78 156,79", 600);
    SclSetScrollBar(bar(), 50, 0, 100, 10);
    drag("moved", "156,78 156,83", 600);
    SclSetScrollBar(bar(), 99, 0, 100, 10);
    drag("limit", "156,135 156,135", 800);
    probeEnd();
    return 0;
}
