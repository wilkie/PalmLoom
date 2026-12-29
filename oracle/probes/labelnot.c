/*
 * FrmCopyLabel of what is not a label, as AppMan copies one over a
 * button's: what it reads after, off the screen and on it, and a
 * label the same way.
 */

#include "probe.h"
#include "picture.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;
    ControlPtr button;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    button = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1001));
    FrmCopyLabel(form, 1002, "Two");
    probe("label", "1002", FrmGetLabel(form, 1002));
    FrmCopyLabel(form, 1001, "New");
    probe("button", "copied", CtlGetLabel(button));
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    FrmCopyLabel(form, 1001, "Now");
    probe("button", "copied, drawn", CtlGetLabel(button));
    picture("copied, drawn");
    probeEnd();
    return 0;
}
