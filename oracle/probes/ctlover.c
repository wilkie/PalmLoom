/*
 * Checkboxes, triggers and buttons of each frame, drawn with their form
 * and then by CtlDrawControl over lines, off and on (their attribute set),
 * with their labels and with an empty one and none: the screen by hash
 * after each (picture.h).
 */

#include "probe.h"
#include "picture.h"

static FormType *form;

static void lines(void)
{
    Coord y;

    for (y = 17; y < 160; y += 3)
        WinDrawLine(0, y, 159, y);
}

static void each(const Char *how, Boolean on, Boolean label, Char *text)
{
    UInt16 id;
    ControlType *control;
    Char what[60];

    lines();
    for (id = 3901; id <= 3911; id++) {
        control = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
        control->attr.on = on;
        if (label)
            control->text = text;
        CtlDrawControl(control);
        StrCopy(what, how);
        StrCat(what, " ");
        StrIToA(what + StrLen(what), id);
        picture(what);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3900);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    each("off", false, false, NULL);
    each("on", true, false, NULL);
    each("off again", false, false, NULL);
    each("empty", false, true, "");
    each("empty on", true, true, "");
    each("none", false, true, NULL);
    each("none on", true, true, NULL);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
