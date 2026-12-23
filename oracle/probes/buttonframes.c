/*
 * Buttons by their frames: a bold one, one bold in the bold font, a
 * rectangle's, and a plain one, the form drawn.
 */

#include "probe.h"
#include "picture.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    probeEnd();
    return 0;
}
