/*
 * Controls and a list given their events: first by the form, then by a
 * program that calls CtlHandleEvent and LstHandleEvent itself, a form's
 * handler never called.
 *
 * * `edge`: the pen put down on a button and lifted in its last row, on
 *   its frame, and a row past that.
 * * `lone`: a push button in no group, tapped twice.
 * * `group`: a push button of a group, the pen dragged off it.
 * * `disabled`: a disabled button tapped.
 * * `direct`: the same and others, by the program: each penDownEvent given
 *   to every control and the list, what each answers recorded; each event
 *   that comes of it to the control or list it names, one of a control's
 *   to another control first.
 * * `late`: a repeating button's enter event given it when the pen has
 *   been lifted.
 * * `hidden`: a hidden button's and a hidden list's.
 *
 * The form is in ctlhandle.rcp.
 */

#include "probe.h"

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
    case lstExitEvent:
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

static Boolean direct, late;

static const UInt16 ids[] = {1801, 1802, 1803, 1804, 1805, 1806, 1807, 1808};
#define IDS 8

static void *object(UInt16 id)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

/* An event given to what it is for, by the program; what it answers. */
static void give(EventType *e, const Char *args)
{
    Int16 i;

    switch (e->eType) {
    case penDownEvent:
        for (i = 0; i < IDS; i++) {
            Boolean took = i == IDS - 1 ? LstHandleEvent(object(ids[i]), e)
                                        : CtlHandleEvent(object(ids[i]), e);

            if (took)
                number("taken by", args, ids[i]);
        }
        break;
    case ctlEnterEvent:
        if (late)
            SysTaskDelay(60);
        i = e->data.ctlEnter.controlID == 1801 ? 1802 : 1801;
        number("other", args, CtlHandleEvent(object(i), e));
        /* fall through */
    case ctlRepeatEvent:
        number("control", args, CtlHandleEvent(e->data.ctlEnter.pControl, e));
        break;
    case ctlSelectEvent:
    case ctlExitEvent:
        number("control", args, CtlHandleEvent(e->data.ctlEnter.pControl, e));
        break;
    case lstEnterEvent:
    case lstSelectEvent:
    case lstExitEvent:
        number("list", args, LstHandleEvent(e->data.lstEnter.pList, e));
        break;
    default:
        break;
    }
}

/* Takes events until the pen is up and ten nil events have come,
 * recording the rest and giving them to the form, or what they are for. */
static void events(const Char *name)
{
    EventType e;
    Char args[48];
    Int16 n = 0, quiet = 0, i;
    Int16 x, y;
    Boolean down;

    for (i = 0; i < 400 && quiet < 10; i++) {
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
        if (direct)
            give(&e, args);
        else
            number("dispatched", args, FrmDispatchEvent(&e));
    }
    named(args, name, 0);
    for (i = 0; i < 6; i++) {
        named(args, name, ids[i]);
        number("value", args, CtlGetValue(object(ids[i])));
    }
    number("list", name, LstGetSelection(object(1808)));
}

static void tap(const Char *name, Int16 x, Int16 y, Int16 ms)
{
    Char args[32];
    Char *p;

    probeNote(name);
    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    probeNumber(p, y);
    probeNumber(probeResult, ms);
    probe("pen", args, probeResult);
    events(name);
}

static void drag(const Char *name, const Char *points)
{
    Char args[80];

    probeNote(name);
    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after 0");
    probe("pen", args, "400");
    events(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    form = FrmInitForm(1800);
    FrmSetActiveForm(form);
    FrmSetEventHandler(form, handler);
    CtlSetEnabled(object(1807), false);
    FrmDrawForm(form);

    drag("edge in", "25,26 25,31");
    drag("edge frame", "25,26 25,32");
    drag("edge past", "25,26 25,34");
    tap("lone", 70, 66, 200);
    tap("lone again", 70, 66, 200);
    tap("group", 20, 66, 200);
    drag("group off", "41,66 41,90");
    tap("group again", 20, 66, 200);
    tap("disabled", 120, 26, 200);

    direct = true;
    tap("direct frame", 25, 32, 200);
    tap("direct button", 25, 26, 200);
    tap("direct tick", 16, 46, 200);
    drag("direct tick off", "16,46 16,90");
    tap("direct lone", 70, 66, 200);
    tap("direct group", 41, 66, 200);
    tap("direct repeat", 76, 46, 500);
    tap("direct disabled", 120, 26, 200);
    tap("direct list", 116, 97, 200);
    drag("direct list off", "116,97 80,97");
    late = true;
    tap("late", 76, 46, 200);
    late = false;
    FrmHideObject(form, FrmGetObjectIndex(form, 1801));
    FrmHideObject(form, FrmGetObjectIndex(form, 1808));
    tap("hidden", 25, 26, 200);
    tap("hidden list", 116, 97, 200);
    probeEnd();
    return 0;
}
