/*
 * FrmHideObject and FrmShowObject of a form's fields as its focus is on
 * one: whether the insertion point is enabled and where, the form's
 * focus, and the display, after each. The field with the focus shown
 * again; the other hidden and shown; the focus set on the field while it
 * is hidden, then shown; shown with the focus on none; and hidden and
 * shown before the form is drawn, then drawn.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void state(const Char *what)
{
    Int16 x = -1, y = -1;
    InsPtGetLocation(&x, &y);
    number("enabled", what, InsPtEnabled());
    number("x", what, x);
    number("y", what, y);
    number("focus", what, FrmGetFocus(FrmGetActiveForm()));
    picture(what);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2400);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 2401));
    state("focused");
    FrmHideObject(form, FrmGetObjectIndex(form, 2402));
    state("other hidden");
    FrmShowObject(form, FrmGetObjectIndex(form, 2402));
    state("other shown");
    FrmHideObject(form, FrmGetObjectIndex(form, 2401));
    state("focused hidden");
    FrmShowObject(form, FrmGetObjectIndex(form, 2401));
    state("focused shown");
    FrmHideObject(form, FrmGetObjectIndex(form, 2402));
    FrmSetFocus(form, FrmGetObjectIndex(form, 2402));
    state("focus set on one hidden");
    FrmShowObject(form, FrmGetObjectIndex(form, 2402));
    state("and it shown");
    FrmSetFocus(form, noFocus);
    state("no focus");
    FrmHideObject(form, FrmGetObjectIndex(form, 2402));
    FrmShowObject(form, FrmGetObjectIndex(form, 2402));
    state("hidden and shown with none");
    FrmEraseForm(form);
    FrmDeleteForm(form);

    form = FrmInitForm(2400);
    FrmSetActiveForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 2401));
    FrmHideObject(form, FrmGetObjectIndex(form, 2401));
    FrmShowObject(form, FrmGetObjectIndex(form, 2401));
    number("enabled", "undrawn, hidden and shown", InsPtEnabled());
    FrmDrawForm(form);
    state("then drawn");
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
