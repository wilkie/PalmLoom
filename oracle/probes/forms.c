/*
 * Forms: going to one and popping one up, and the events that brings;
 * what a form says of itself and its objects; controls' values; objects
 * hidden and shown; each screen drawn, by its hash (picture.h), its text
 * being the ROM's glyphs. The forms are in forms.rcp.
 *
 * * `goto`: FrmGotoForm, and each event it queues, handled as a program
 *   handles it: frmLoadEvent by FrmInitForm and FrmSetActiveForm,
 *   frmOpenEvent by FrmDrawForm.
 * * `form`: the form, its window, its title, and each object's type, id,
 *   bounds and index.
 * * `controls`: values set and got, the push buttons' group, labels.
 * * `shown`: objects hidden and shown, and controls disabled.
 * * `popup`: FrmPopupForm of the modal form, its events, and
 *   FrmReturnToForm.
 * * `again`: FrmGotoForm to the modal form, from the first, and FrmCloseAllForms.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"
#include "picture.h"

#define MainForm 1000
#define DialogForm 1100

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* A rectangle as its left, top, width and height. */
static Char *probeRectangle(Char *out, const RectangleType *r)
{
    out = probeNumber(out, r->topLeft.x);
    *out++ = ' ';
    out = probeNumber(out, r->topLeft.y);
    *out++ = ' ';
    out = probeNumber(out, r->extent.x);
    *out++ = ' ';
    return probeNumber(out, r->extent.y);
}

static void named(Char *out, const Char *what, Int32 n)
{
    StrCopy(out, what);
    out += StrLen(out);
    *out++ = ' ';
    probeNumber(out, n);
}

/* The windows forms have had, latest last, and what to call each: a
 * window's handle is where it is in memory, which is not to be compared,
 * so an event's handles are recorded by name. */
static WinHandle windows[8];
static const Char *windowNames[8];
static Int16 windowCount;

static void known(WinHandle w, const Char *name)
{
    if (windowCount < 8) {
        windows[windowCount] = w;
        windowNames[windowCount++] = name;
    }
}

static const Char *whose(WinHandle w)
{
    Int16 i;

    if (!w)
        return "nil";
    if (w == WinGetDisplayWindow())
        return "display";
    for (i = windowCount - 1; i >= 0; i--)
        if (windows[i] == w)
            return windowNames[i];
    return "other";
}

/* A form's handler that handles nothing, so FrmHandleEvent does all: a
 * form without one is a fatal error to FrmDispatchEvent, "Form.c,
 * Line:3772, No event handler" [measured]. */
static Boolean handler(EventType *e)
{
    return false;
}

/* Takes events until a nil one, at most eight, handling the forms'. */
static void events(const Char *name)
{
    EventType e;
    Char args[48];
    Int16 i;
    FormType *form;

    for (i = 0; i < 8; i++) {
        MemSet(&e, sizeof e, 0xAA);
        EvtGetEvent(&e, 0);
        named(args, name, i);
        if (e.eType == winEnterEvent || e.eType == winExitEvent) {
            /* The entered window and the exited one, by name. */
            Char *p = probeHex(probeResult, (const UInt8 *)&e, 8);
            *p++ = ' ';
            StrCopy(p, whose(e.data.winEnter.enterWindow));
            StrCat(p, " ");
            StrCat(p, whose(e.data.winEnter.exitWindow));
            p += StrLen(p);
            *p++ = ' ';
            probeHex(p, (const UInt8 *)&e + 16, 8);
        } else
            probeHex(probeResult, (const UInt8 *)&e, sizeof e);
        probe("event", args, probeResult);
        if (e.eType == nilEvent)
            return;
        if (e.eType == frmLoadEvent) {
            form = FrmInitForm(e.data.frmLoad.formID);
            FrmSetActiveForm(form);
            FrmSetEventHandler(form, handler);
            known(FrmGetWindowHandle(form),
                  e.data.frmLoad.formID == MainForm ? "main" : "dialog");
        } else if (e.eType == frmOpenEvent) {
            FrmDrawForm(FrmGetActiveForm());
            picture(args);
        } else if (e.eType == frmCloseEvent) {
            FrmDispatchEvent(&e);
            picture(args);
        }
    }
}

static void describe(FormType *form, const Char *name)
{
    Char args[48];
    UInt16 i, n;
    RectangleType r;
    const Char *title;

    named(args, name, 0);
    number("form id", name, FrmGetFormId(form));
    number("active form id", name, FrmGetActiveFormID());
    number("is the active form", name, FrmGetActiveForm() == form);
    number("is the first form", name, FrmGetFirstForm() == form);
    number("window is the draw window", name, FrmGetWindowHandle(form) == WinGetDrawWindow());
    number("window is the active window", name, FrmGetWindowHandle(form) == WinGetActiveWindow());
    number("visible", name, FrmVisible(form));
    WinGetWindowFrameRect(FrmGetWindowHandle(form), &r);
    probeRectangle(probeResult, &r);
    probe("frame rect", name, probeResult);
    FrmGetFormBounds(form, &r);
    probeRectangle(probeResult, &r);
    probe("form bounds", name, probeResult);
    title = FrmGetTitle(form);
    probe("title", name, title ? title : "(nil)");
    n = FrmGetNumberOfObjects(form);
    number("objects", name, n);
    for (i = 0; i < n; i++) {
        UInt16 id = FrmGetObjectId(form, i);
        Char *p;

        named(args, name, i);
        p = probeNumber(probeResult, FrmGetObjectType(form, i));
        *p++ = ' ';
        p = probeNumber(p, id);
        *p++ = ' ';
        p = probeNumber(p, id ? FrmGetObjectIndex(form, id) : -1);
        *p++ = ' ';
        FrmGetObjectBounds(form, i, &r);
        probeRectangle(p, &r);
        probe("object", args, probeResult);
    }
    /* FrmGetObjectIndex of an id not in the form is a fatal error,
     * "Form.c, Line:1281, Object not in form" [measured]. */
}

static ControlType *control(FormType *form, UInt16 id)
{
    return (ControlType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    Char args[48];
    UInt16 id;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("goto");
    FrmGotoForm(MainForm);
    number("available", "after goto", EvtEventAvail());
    events("goto main");

    probeNote("form");
    form = FrmGetActiveForm();
    describe(form, "main");

    probeNote("controls");
    for (id = 1005; id <= 1009; id++) {
        named(args, "value", id);
        number("control", args, CtlGetValue(control(form, id)));
    }
    CtlSetValue(control(form, 1005), 1);
    picture("checked");
    number("control", "checked", CtlGetValue(control(form, 1005)));
    CtlSetValue(control(form, 1005), 7);
    number("control", "set to 7", CtlGetValue(control(form, 1005)));
    CtlSetValue(control(form, 1005), 0);
    FrmSetControlGroupSelection(form, 1, 1007);
    picture("B selected");
    number("group", "B selected", FrmGetControlGroupSelection(form, 1));
    number("control", "A", CtlGetValue(control(form, 1006)));
    number("control", "B", CtlGetValue(control(form, 1007)));
    FrmSetControlGroupSelection(form, 1, 1006);
    number("group", "A selected", FrmGetControlGroupSelection(form, 1));
    number("control", "B after", CtlGetValue(control(form, 1007)));
    probe("label", "Pick", CtlGetLabel(control(form, 1008)));
    CtlSetLabel(control(form, 1008), "Chosen");
    picture("relabelled");
    FrmSetControlValue(form, FrmGetObjectIndex(form, 1005), 1);
    number("control", "by FrmGetControlValue",
           FrmGetControlValue(form, FrmGetObjectIndex(form, 1005)));
    picture("checked by the form");

    probeNote("shown");
    FrmHideObject(form, FrmGetObjectIndex(form, 1001));
    picture("OK hidden");
    FrmHideObject(form, FrmGetObjectIndex(form, 1010));
    picture("list hidden");
    FrmShowObject(form, FrmGetObjectIndex(form, 1001));
    picture("OK shown");
    CtlSetEnabled(control(form, 1014), false);
    number("control", "Bold enabled", CtlEnabled(control(form, 1014)));
    picture("Bold disabled");
    CtlSetUsable(control(form, 1014), false);
    picture("Bold not usable");
    FrmDrawForm(form);
    picture("drawn again");
    describe(form, "main again");

    probeNote("popup");
    FrmPopupForm(DialogForm);
    events("popup");
    describe(FrmGetActiveForm(), "dialog");
    FrmReturnToForm(0);
    picture("returned");
    number("active form id", "returned", FrmGetActiveFormID());
    events("returned");

    probeNote("again");
    FrmGotoForm(DialogForm);
    events("goto dialog");
    number("first is the active", "goto dialog", FrmGetFirstForm() == FrmGetActiveForm());
    FrmCloseAllForms();
    picture("all closed");
    number("active form", "all closed", FrmGetActiveForm() != 0);
    events("all closed");

    probeEnd();
    return 0;
}
