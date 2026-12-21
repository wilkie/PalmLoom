/*
 * WinSetActiveWindow: a form drawn and active, and an off-screen window
 * of 16 by 16; the active and draw windows, named, as each step leaves
 * them, and the events the next EvtGetEvent calls give, each with its
 * windows, until a nil one. Set active: the off-screen window; the
 * form's again; the form's once more, already active.
 */

#include "probe.h"

static FormType *form;
static WinHandle offscreen;

static const Char *name(WinHandle w)
{
    if (w == NULL)
        return "nil";
    if (w == FrmGetWindowHandle(form))
        return "form";
    if (w == offscreen)
        return "offscreen";
    if (w == WinGetDisplayWindow())
        return "display";
    return "other";
}

static void windows(const Char *when)
{
    Char *p = probeResult;
    StrCopy(p, name(WinGetActiveWindow()));
    StrCat(p, " ");
    StrCat(p, name(WinGetDrawWindow()));
    probe("windows", when, probeResult);
}

static void events(const Char *when)
{
    EventType event;
    Int16 i;
    Char *p;

    for (i = 0; i < 6; i++) {
        EvtGetEvent(&event, 0);
        p = probeNumber(probeResult, event.eType);
        if (event.eType == winEnterEvent || event.eType == winExitEvent) {
            *p++ = ' ';
            StrCopy(p, name(event.data.winEnter.enterWindow));
            StrCat(p, " ");
            StrCat(p, name(event.data.winEnter.exitWindow));
        }
        probe("event", when, probeResult);
        if (event.eType == nilEvent)
            break;
    }
    windows(when);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 error;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    offscreen = WinCreateOffscreenWindow(16, 16, screenFormat, &error);
    events("drawn");

    WinSetActiveWindow(offscreen);
    windows("offscreen set");
    events("offscreen set");

    WinSetActiveWindow(FrmGetWindowHandle(form));
    windows("form set");
    events("form set");

    WinSetActiveWindow(FrmGetWindowHandle(form));
    windows("form set again");
    events("form set again");

    WinDeleteWindow(offscreen, false);
    FrmDeleteForm(form);

    probeEnd();
    return 0;
}
