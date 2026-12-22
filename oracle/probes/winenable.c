/*
 * WinEnableWindow and WinDisableWindow, as Puzzle calls the first: a
 * window's windowFlags, the word at its offset 8, read as made, enabled,
 * enabled again, and disabled, of a window off the screen 16 square and
 * of the display's; of a form's, as made, enabled, active and drawn,
 * disabled, and enabled again; and of a modal form's, as made, drawn and
 * enabled.
 */

#include "probe.h"

static void flags(const Char *name, WinHandle w)
{
    probeNumber(probeResult, *(UInt16 *)((UInt8 *)w + 8));
    probe("windowFlags", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WinHandle w, display;
    UInt16 error;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    w = WinCreateOffscreenWindow(16, 16, screenFormat, &error);
    flags("off the screen, made", w);
    WinEnableWindow(w);
    flags("off the screen, enabled", w);
    WinEnableWindow(w);
    flags("off the screen, enabled again", w);
    WinDisableWindow(w);
    flags("off the screen, disabled", w);
    WinDeleteWindow(w, false);

    display = WinGetDisplayWindow();
    flags("the display", display);
    WinDisableWindow(display);
    flags("the display, disabled", display);
    WinEnableWindow(display);
    flags("the display, enabled", display);

    {
        FormType *form = FrmInitForm(1000);
        WinHandle fw = FrmGetWindowHandle(form);

        flags("a form, made", fw);
        WinEnableWindow(fw);
        flags("a form, enabled", fw);
        FrmSetActiveForm(form);
        flags("a form, active", fw);
        FrmDrawForm(form);
        flags("a form, drawn", fw);
        WinDisableWindow(fw);
        flags("a form, disabled", fw);
        WinEnableWindow(fw);
        flags("a form, enabled again", fw);

        {
            FormType *modal = FrmInitForm(1100);
            WinHandle mw = FrmGetWindowHandle(modal);

            flags("a modal form, made", mw);
            FrmSetActiveForm(modal);
            FrmDrawForm(modal);
            flags("a modal form, drawn", mw);
            WinEnableWindow(mw);
            flags("a modal form, enabled", mw);
            FrmEraseForm(modal);
            FrmDeleteForm(modal);
        }
        flags("a form, after the modal form", fw);
        FrmSetActiveForm(form);
        flags("a form, active again", fw);
        FrmEraseForm(form);
        FrmDeleteForm(form);
    }

    probeEnd();
    return 0;
}
