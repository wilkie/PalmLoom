/*
 * Controls of six kinds, drawn with their form and then made not usable by
 * CtlSetUsable, which leaves them on the screen: each given another label,
 * turned on, drawn and erased; and after every call its attributes and
 * bounds, and the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static const Char *const names[] = { "button", "push", "repeat", "check", "popup", "selector" };
    static const Char *const calls[] = { "CtlSetUsable", "CtlSetLabel", "CtlSetValue", "CtlDrawControl", "CtlEraseControl" };
    FormType *form;
    UInt16 which, call;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(4020);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    for (which = 0; which < 6; which++) {
        ControlType *control = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4021 + which));

        for (call = 0; call < 5; call++) {
            UInt16 attr;
            Char *p = probeResult;

            if (call == 0)
                CtlSetUsable(control, false);
            else if (call == 1)
                CtlSetLabel(control, "New");
            else if (call == 2)
                CtlSetValue(control, 1);
            else if (call == 3)
                CtlDrawControl(control);
            else
                CtlEraseControl(control);
            MemMove(&attr, &control->attr, 2);
            p = probeNumber(p, attr);
            *p++ = ' ';
            p = probeNumber(p, control->bounds.topLeft.x);
            *p++ = ' ';
            *probeNumber(p, control->bounds.extent.x) = 0;
            probe(calls[call], names[which], probeResult);
            picture(names[which]);
        }
    }
    probeEnd();
    return 0;
}
