/*
 * What a form's fields and push buttons leave of what was drawn under
 * them, as Sums draws its lines and Star Battle its buttons: the screen's
 * top 110 rows black, then a form drawn over them of a single-line field
 * 20 high, underlined and not, a multi-line one 25 high, three push
 * buttons side by side with the last on, one alone on, and two side by
 * side with the first on; each without text. Pictured drawn, the fields
 * drawn again, and the middle of the three turned on.
 */

#include "probe.h"
#include "picture.h"

static ControlPtr control(FormPtr form, UInt16 id)
{
    return (ControlPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;
    RectangleType r = {{0, 0}, {160, 110}};

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmSetControlGroupSelection(form, 1, 5);
    CtlSetValue(control(form, 6), 1);
    CtlSetValue(control(form, 8), 1);
    WinDrawRectangle(&r, 0);
    FrmDrawForm(form);
    picture("drawn");
    WinDrawRectangle(&r, 0);
    FldDrawField((FieldPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1)));
    FldDrawField((FieldPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2)));
    FldDrawField((FieldPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 7)));
    picture("fields again");
    FrmSetControlGroupSelection(form, 1, 4);
    picture("middle on");
    probeEnd();
    return 0;
}
