/*
 * Buttons with rounded frames at the top of a titled form, as Reversi has
 * its New Game: one whose top is the form's second row, so that its
 * frame's top is the first, one at the first row, whose frame's top would
 * be above the screen, and one lower for its like. The form in
 * buttontop.rcp drawn, pictured by its rows.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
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
