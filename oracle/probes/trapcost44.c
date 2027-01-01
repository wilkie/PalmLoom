/*
 * As trapcost, of what a loop of events does with each that is not nil:
 * SysHandleEvent, MenuHandleEvent, FrmHandleEvent and FrmDispatchEvent of
 * a character, a pen down where nothing is, a pen up, a pen moved, a
 * control selected and a window entered; the pen down, which takes the
 * longest, the fewest times.
 */

#include "probe.h"

#define TIMES 5000

static Boolean handler(EventType *e)
{
    return false;
}

static void handled(const Char *name, EventType *given)
{
    static const Char *const calls[4] = {"SysHandleEvent ", "MenuHandleEvent ", "FrmHandleEvent ", "FrmDispatchEvent "};
    FormPtr form = FrmGetActiveForm();
    EventType e;
    UInt32 before;
    UInt16 call, i, times = given->eType == penDownEvent ? 900 : TIMES;
    Err err;
    Char args[48];

    for (call = 0; call < 4; call++) {
        before = TimGetTicks();
        while (TimGetTicks() == before)
            ;
        before = TimGetTicks();
        for (i = 0; i < times; i++) {
            e = *given;
            if (call == 0)
                SysHandleEvent(&e);
            else if (call == 1)
                MenuHandleEvent(0, &e, &err);
            else if (call == 2)
                FrmHandleEvent(form, &e);
            else
                FrmDispatchEvent(&e);
        }
        probeNumber(probeResult, (Int32)(TimGetTicks() - before));
        StrCopy(args, calls[call]);
        StrCat(args, name);
        probe("ticks", args, probeResult);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;
    EventType e;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmSetEventHandler(form, (FormEventHandlerPtr)handler);
    FrmDrawForm(form);
    MemSet(&e, sizeof(e), 0);
    handled("nil", &e);
    e.eType = keyDownEvent;
    e.data.keyDown.chr = 'x';
    handled("a character", &e);
    MemSet(&e, sizeof(e), 0);
    e.eType = penMoveEvent;
    e.screenX = 80;
    e.screenY = 100;
    handled("pen moved", &e);
    e.eType = penUpEvent;
    handled("pen up", &e);
    e.eType = penDownEvent;
    e.penDown = true;
    handled("pen down, nothing there", &e);
    MemSet(&e, sizeof(e), 0);
    e.eType = ctlSelectEvent;
    e.data.ctlSelect.controlID = 1100;
    handled("control selected", &e);
    MemSet(&e, sizeof(e), 0);
    e.eType = winEnterEvent;
    e.data.winEnter.enterWindow = FrmGetWindowHandle(form);
    handled("window entered", &e);
    probeEnd();
    return 0;
}
