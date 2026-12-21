/*
 * Popup triggers' arrows: where the triangle is drawn in a trigger of
 * each text font (std, bold, large, large bold), in bounds of the font's
 * height, taller and shorter (popuparrow.rcp). The form drawn, and its
 * picture: `drawn`.
 */

#include "probe.h"
#include "picture.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    FrmDeleteForm(form);

    probeEnd();
    return 0;
}
