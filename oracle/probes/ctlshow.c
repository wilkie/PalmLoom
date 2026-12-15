/*
 * CtlShowControl and CtlHideControl: a control not usable shown before its
 * form is drawn, and after; one shown hidden, and shown again; each
 * control's usable and visible attributes after, and each screen by its
 * hash; then the form drawn again. Then CtlSetUsable on a form not yet
 * drawn and on one drawn, each followed by the form drawn.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;

static ControlType *control(UInt16 id)
{
    return (ControlType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void attrs(const Char *name)
{
    Char *p = probeResult;
    UInt16 id;

    for (id = 1001; id <= 1003; id++) {
        ControlType *c = control(id);

        p = probeNumber(p, c->attr.usable);
        *p++ = ' ';
        p = probeNumber(p, c->attr.visible);
        *p++ = ' ';
    }
    p[-1] = 0;
    probe("usable visible", name, probeResult);
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    CtlShowControl(control(1002));
    attrs("checkbox shown before the form is drawn");
    FrmDrawForm(form);
    attrs("form drawn");
    CtlShowControl(control(1001));
    attrs("button shown");
    CtlHideControl(control(1003));
    attrs("other button hidden");
    CtlShowControl(control(1003));
    attrs("other button shown again");
    CtlShowControl(control(1003));
    attrs("shown once more");
    CtlHideControl(control(1002));
    attrs("checkbox hidden");
    FrmDrawForm(form);
    attrs("form drawn again");
    FrmDeleteForm(form);

    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    CtlSetUsable(control(1003), false);
    attrs("other button not usable before the form is drawn");
    FrmDrawForm(form);
    attrs("second form drawn");
    CtlSetUsable(control(1003), true);
    attrs("other button usable again, drawn form");
    FrmDrawForm(form);
    attrs("second form drawn again");
    CtlSetUsable(control(1003), false);
    attrs("other button not usable, drawn form");
    FrmDrawForm(form);
    attrs("second form drawn a third time");
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
