/*
 * FrmSetActiveForm of no form, as Gomoku and Reptoids call it once the
 * form is deleted: with the form still there, and after it is deleted;
 * what is active, what is drawn in, and whether another form works after.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void told(const Char *when, FormPtr form)
{
    number("active form", when, FrmGetActiveForm() == 0 ? 0 : FrmGetActiveForm() == form ? 1 : 2);
    number("draw window", when,
           WinGetDrawWindow() == 0 ? 0 : WinGetDrawWindow() == FrmGetWindowHandle(form) ? 1
           : WinGetDrawWindow() == WinGetDisplayWindow() ? 3 : 2);
    number("active window", when,
           WinGetActiveWindow() == 0 ? 0 : WinGetActiveWindow() == FrmGetWindowHandle(form) ? 1
           : WinGetActiveWindow() == WinGetDisplayWindow() ? 3 : 2);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form, next;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    told("before", form);
    FrmSetActiveForm(0);
    told("none", form);
    FrmSetActiveForm(form);
    told("again", form);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    FrmSetActiveForm(0);
    number("active form", "deleted", FrmGetActiveForm() == 0);
    next = FrmInitForm(1000);
    FrmSetActiveForm(next);
    FrmDrawForm(next);
    told("next", next);
    probeEnd();
    return 0;
}
