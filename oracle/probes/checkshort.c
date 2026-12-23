/*
 * Check boxes shorter than their font's line, and narrower than their
 * label, as Palmtration's: 10 wide, and 10, 9 and 8 high; and in the bold
 * and large fonts, shorter than theirs. The form drawn.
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
