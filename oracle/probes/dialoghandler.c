/*
 * FrmDoDialog of a form given a handler by FrmSetEventHandler: every event
 * the handler has, but nil ones, as its type and what it names, whether the
 * form had been drawn, the pictures (their hashes, picture.h), and what
 * FrmDoDialog answers.
 *
 * * `controls`: each of its controls tapped: a checkbox, a push button, a
 *   selector trigger, a repeating button, a list's row, a gadget the
 *   handler draws in, a button whose ctlSelectEvent the handler takes, so
 *   the dialog stays, and OK.
 * * `keys`: a dialog with a field: letters typed, of which the handler
 *   takes the "q", then a "!", for which it hits OK with
 *   CtlHitControl.
 * * `plain`: the first without its handler, a list's row and a selector
 *   trigger and a repeating button tapped, then OK.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static UInt16 events;
static Boolean on;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void tap(Int16 x, Int16 y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    StrCopy(p, " after ");
    probeNumber(p + 7, after);
    probe("pen", args, "100");
}

static UInt16 named(const EventType *e)
{
    switch (e->eType) {
    case ctlEnterEvent:
    case ctlSelectEvent:
    case ctlExitEvent:
    case ctlRepeatEvent:
        return e->data.ctlEnter.controlID;
    case lstEnterEvent:
    case lstSelectEvent:
        return e->data.lstEnter.listID;
    case fldEnterEvent:
    case fldChangedEvent:
        return e->data.fldEnter.fieldID;
    case frmOpenEvent:
    case frmLoadEvent:
    case frmCloseEvent:
    case frmTitleEnterEvent:
    case frmTitleSelectEvent:
        return e->data.frmLoad.formID;
    case keyDownEvent:
        return e->data.keyDown.chr;
    default:
        return 0;
    }
}

static Boolean handler(EventType *e)
{
    FormType *form = FrmGetActiveForm();
    Char args[16];
    RectangleType r;

    if (e->eType == nilEvent)
        return false;
    probeNumber(args, ++events);
    probeNumber(probeResult, e->eType);
    StrCat(probeResult, " ");
    probeNumber(probeResult + StrLen(probeResult), named(e));
    probe("event", args, probeResult);
    if (e->eType == ctlSelectEvent && e->data.ctlSelect.controlID == 2502) {
        WinDrawLine(100, 70, 140, 90);
        return true;
    }
    if (e->eType == penDownEvent) {
        r.topLeft.x = 5;
        r.topLeft.y = 60;
        r.extent.x = 30;
        r.extent.y = 30;
        if (FrmGetFormId(form) == 2500 && RctPtInRectangle(e->screenX, e->screenY, &r)) {
            WinDrawRectangle(&r, 0);
            return true;
        }
    }
    if (e->eType == keyDownEvent && e->data.keyDown.chr == 'q')
        return true;
    if (e->eType == keyDownEvent && e->data.keyDown.chr == '!') {
        CtlHitControl((ControlType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2521)));
        return true;
    }
    return false;
}

static void done(const Char *what, UInt16 id, Boolean handled)
{
    FormType *form = FrmInitForm(id);

    if (handled)
        FrmSetEventHandler(form, handler);
    if (id == 2520)
        FrmSetFocus(form, FrmGetObjectIndex(form, 2523));
    number("FrmDoDialog", what, FrmDoDialog(form));
    if (id == 2520)
        number("length", what, FldGetTextLength((FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2523))));
    else {
        number("the checkbox", what, CtlGetValue((ControlType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2503))));
        number("the push button", what, FrmGetControlGroupSelection(form, 1));
        number("the list", what, LstGetSelection((ListType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2508))));
    }
    FrmDeleteForm(form);
    on = InsPtEnabled();
    InsPtEnable(false);
    picture(what);
    InsPtEnable(on);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *behind;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    behind = FrmInitForm(2530);
    FrmSetActiveForm(behind);
    FrmDrawForm(behind);

    probeNote("controls");
    pictureLater("up", 600);
    tap(20, 66, 1200);
    tap(40, 86, 2400);
    tap(80, 66, 3600);
    tap(82, 86, 4800);
    tap(115, 76, 6000);
    tap(15, 115, 7200);
    tap(70, 146, 8400);
    pictureLater("tapped", 9600);
    tap(145, 135, 10200);
    tap(20, 146, 11400);
    done("controls", 2500, true);

    probeNote("keys");
    probe("key", "type a after 1200", "0");
    tap(145, 125, 1900);
    probe("key", "type qb after 2400", "0");
    tap(145, 125, 3100);
    probe("key", "type ! after 3600", "0");
    tap(145, 125, 4300);
    done("keys", 2520, true);

    probeNote("plain");
    tap(115, 76, 1200);
    tap(80, 66, 2400);
    tap(82, 86, 3600);
    pictureLater("plain tapped", 4800);
    tap(20, 146, 5400);
    done("plain", 2500, false);

    FrmEraseForm(behind);
    FrmDeleteForm(behind);
    probeEnd();
    return 0;
}
