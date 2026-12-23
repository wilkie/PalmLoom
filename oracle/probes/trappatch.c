/*
 * SysSetTrapAddress of WinAddWindow, as Image Viewer and PilotCE patch
 * it: its answer, and SysGetTrapAddress after; then each call of the
 * patch, which chains to the routine it replaced, as forms, windows and
 * an alert are made, drawn and gone: which call made it, and whether the
 * window is the one made. The old routine put back at the end, and
 * SysGetTrapAddress again.
 */

#include "probe.h"
#include "picture.h"

typedef void (*AddWindow)(WinHandle);

static AddWindow old;
static UInt16 calls;
static const Char *during;
static WinHandle last;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void patch(WinHandle window)
{
    Char args[40];

    calls++;
    last = window;
    StrPrintF(args, "%s, call %d", during, calls);
    probe("WinAddWindow", args, "called");
    old(window);
}

static void step(const Char *name)
{
    during = name;
    calls = 0;
    last = 0;
}

static void done(const Char *name, WinHandle made)
{
    Char args[40];

    StrPrintF(args, "%s, calls", name);
    number("WinAddWindow", args, calls);
    if (calls) {
        StrPrintF(args, "%s, the window made", name);
        number("WinAddWindow", args, last == made);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form, dialog;
    WinHandle window;
    Err err;
    RectangleType r = {{20, 20}, {40, 30}};
    UInt16 error;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    old = (AddWindow)SysGetTrapAddress(sysTrapWinAddWindow);
    err = SysSetTrapAddress(sysTrapWinAddWindow, (void *)patch);
    number("SysSetTrapAddress", "answer", err);
    number("SysGetTrapAddress", "the patch", SysGetTrapAddress(sysTrapWinAddWindow) == (void *)patch);

    step("FrmInitForm");
    form = FrmInitForm(1000);
    done("FrmInitForm", FrmGetWindowHandle(form));
    step("FrmSetActiveForm");
    FrmSetActiveForm(form);
    done("FrmSetActiveForm", 0);
    step("FrmDrawForm");
    FrmDrawForm(form);
    done("FrmDrawForm", 0);
    step("WinCreateWindow");
    window = WinCreateWindow(&r, simpleFrame, false, false, &error);
    done("WinCreateWindow", window);
    WinDeleteWindow(window, false);
    step("WinCreateOffscreenWindow");
    window = WinCreateOffscreenWindow(40, 30, screenFormat, &error);
    done("WinCreateOffscreenWindow", window);
    WinDeleteWindow(window, false);
    step("dialog FrmInitForm");
    dialog = FrmInitForm(1100);
    done("dialog FrmInitForm", FrmGetWindowHandle(dialog));
    step("dialog FrmDrawForm");
    FrmSetActiveForm(dialog);
    FrmDrawForm(dialog);
    done("dialog FrmDrawForm", 0);
    FrmEraseForm(dialog);
    FrmDeleteForm(dialog);
    FrmSetActiveForm(form);
    picture("drawn");

    SysSetTrapAddress(sysTrapWinAddWindow, (void *)old);
    number("SysGetTrapAddress", "put back", SysGetTrapAddress(sysTrapWinAddWindow) == (void *)old);
    probeEnd();
    return 0;
}
