/*
 * A form's bitmap hidden once it is drawn, as Salvo hides its ships'
 * pictures: the form drawn, pictured; FrmHideObject of the bitmap,
 * pictured, and its usable bit read back; the form drawn again, pictured;
 * FrmShowObject, pictured; and the form drawn again.
 */

#include "probe.h"
#include "picture.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;
    UInt16 index = 1;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    FrmHideObject(form, index);
    picture("hidden");
    probeNumber(probeResult, (*(UInt16 *)FrmGetObjectPtr(form, index) & 0x8000) != 0);
    probe("usable", "hidden", probeResult);
    FrmDrawForm(form);
    picture("drawn hidden");
    FrmShowObject(form, index);
    picture("shown");
    FrmDrawForm(form);
    picture("drawn shown");
    probeEnd();
    return 0;
}
