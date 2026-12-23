/*
 * What GrfSetState draws of Graffiti's state indicator, as Flip Five sets
 * caps lock as its register dialog opens: a form with an indicator drawn,
 * then GrfSetState of caps lock, of the upper shift, of both, of caps
 * lock again, and of none, each pictured.
 */

#include "probe.h"
#include "picture.h"

static void set(Boolean caps, Boolean shift, const Char *name)
{
    GrfSetState(caps, false, shift);
    picture(name);
}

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
    set(true, false, "caps lock");
    set(false, true, "upper shift");
    set(true, true, "both");
    set(true, false, "caps lock again");
    set(false, false, "none");
    probeEnd();
    return 0;
}
