/*
 * What WinGetFirstWindow answers as windows come and go, as Pilot Worm
 * asks it beside WinGetActiveWindow each frame: named as the display, a
 * form's window, a window off the screen or one made, or none, after each
 * of: a form initialised, drawn, made active; an offscreen window made; a
 * second form initialised, drawn and made active; a window made by
 * WinCreateWindow; each deleted again; and the first form erased and
 * deleted. Beside it, WinGetActiveWindow's answer.
 */

#include "probe.h"

static WinHandle known[6];
static const Char *names[6] = {"display", "first form", "offscreen", "second form", "made", "other"};

static const Char *name(WinHandle w)
{
    Int16 i;

    if (!w)
        return "none";
    for (i = 0; i < 5; i++)
        if (known[i] == w)
            return names[i];
    return "other";
}

static void look(const Char *when)
{
    StrCopy(probeResult, name(WinGetFirstWindow()));
    StrCat(probeResult, " ");
    StrCat(probeResult, name(WinGetActiveWindow()));
    probe("first active", when, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr first, second;
    WinHandle off, made;
    RectangleType r = {{10, 10}, {50, 50}};
    UInt16 err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    known[0] = WinGetDisplayWindow();
    look("launch");
    first = FrmInitForm(1000);
    known[1] = FrmGetWindowHandle(first);
    look("first initialised");
    FrmSetActiveForm(first);
    look("first active");
    FrmDrawForm(first);
    look("first drawn");
    off = WinCreateOffscreenWindow(20, 20, screenFormat, &err);
    known[2] = off;
    look("offscreen made");
    second = FrmInitForm(1100);
    known[3] = FrmGetWindowHandle(second);
    look("second initialised");
    FrmDrawForm(second);
    look("second drawn");
    FrmSetActiveForm(second);
    look("second active");
    made = WinCreateWindow(&r, simpleFrame, false, false, &err);
    known[4] = made;
    look("window made");
    WinDeleteWindow(made, false);
    known[4] = 0;
    look("window deleted");
    FrmEraseForm(second);
    look("second erased");
    FrmDeleteForm(second);
    known[3] = 0;
    look("second deleted");
    FrmSetActiveForm(first);
    look("first active again");
    WinDeleteWindow(off, false);
    known[2] = 0;
    look("offscreen deleted");
    FrmEraseForm(first);
    look("first erased");
    FrmDeleteForm(first);
    known[1] = 0;
    look("first deleted");
    probeEnd();
    return 0;
}
