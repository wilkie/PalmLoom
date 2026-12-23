/*
 * What a push button with a label leaves of what is under it, drawn the
 * first time, as Star Battle draws its Easy, Med and Hard: the form drawn
 * with its controls not usable, the screen's top 110 rows then black, and
 * each control made usable and drawn by CtlDrawControl: push buttons
 * labelled, the second of two on, one without a label on, two labelled
 * with the first on, and a button. Pictured after.
 */

#include "probe.h"
#include "picture.h"

static ControlPtr control(FormPtr form, UInt16 id)
{
    return (ControlPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 ids[6] = {4, 5, 6, 8, 9, 10};
    FormPtr form;
    RectangleType r = {{0, 0}, {160, 110}};
    Int16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    for (i = 0; i < 6; i++)
        FrmHideObject(form, FrmGetObjectIndex(form, ids[i]));
    FrmSetControlGroupSelection(form, 1, 5);
    CtlSetValue(control(form, 6), 1);
    CtlSetValue(control(form, 8), 1);
    FrmDrawForm(form);
    picture("form drawn");
    WinDrawRectangle(&r, 0);
    for (i = 0; i < 6; i++) {
        ControlPtr c = control(form, ids[i]);

        CtlSetUsable(c, true);
        CtlDrawControl(c);
    }
    picture("controls drawn");
    probeEnd();
    return 0;
}
