/*
 * Each kind of control by CtlEraseControl, CtlDrawControl, CtlHideControl,
 * CtlSetValue and CtlShowControl, usable, and made not usable first: its
 * attributes after, and the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

static FormType *form;

static void *object(UInt16 id)
{
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void say(const Char *how, UInt16 id)
{
    Char what[60];

    StrCopy(what, how);
    StrCat(what, " ");
    StrIToA(what + StrLen(what), id);
    StrIToH(probeResult, *(UInt16 *)((UInt8 *)object(id) + 14));
    probe("attributes", what, probeResult);
    picture(what);
}

static void controls(Boolean unusable)
{
    UInt16 id;
    ControlType *control;

    for (id = 3961; id <= 3969; id++) {
        control = object(id);
        if (unusable)
            CtlSetUsable(control, false);
        CtlEraseControl(control);
        say("CtlEraseControl", id);
        CtlDrawControl(control);
        say("CtlDrawControl", id);
        CtlShowControl(control);
        if (unusable)
            CtlSetUsable(control, false);
        CtlHideControl(control);
        say("CtlHideControl", id);
        CtlHideControl(control);
        CtlSetValue(control, 1);
        CtlSetValue(control, 0);
        say("CtlSetValue, hidden", id);
        CtlShowControl(control);
        say("CtlShowControl", id);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3960);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    controls(false);
    controls(true);
    probeEnd();
    return 0;
}
