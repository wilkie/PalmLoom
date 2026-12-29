/*
 * As trapcost, of FrmHandleEvent of a pen come down on none of a form's
 * objects, 2,000 times: a form of nothing, of a title short and long, of
 * five buttons and ten, of ten not usable, ten labels, ten fields, five
 * lists, ten gadgets, and ten buttons with a title; its answer; and a pen
 * over all the buttons rather than under them.
 */

#include "probe.h"

static void timed(const Char *name, UInt16 id, Coord x, Coord y)
{
    FormType *form = FrmInitForm(id);
    EventType event;
    UInt32 now, before;
    Boolean handled = false;
    Char *p;
    Int16 i;

    MemSet(&event, sizeof event, 0);
    event.eType = penDownEvent;
    event.penDown = true;
    event.screenX = x;
    event.screenY = y;
    FrmSetActiveForm(form);
    now = TimGetTicks();
    while (TimGetTicks() == now)
        ;
    before = TimGetTicks();
    for (i = 0; i < 2000; i++)
        handled |= FrmHandleEvent(form, &event);
    p = probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    *p++ = ' ';
    probeNumber(p, handled);
    probe("FrmHandleEvent", name, probeResult);
    FrmDeleteForm(form);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    timed("nothing", 1000, 80, 150);
    timed("a title", 1100, 80, 150);
    timed("a long title", 1200, 80, 150);
    timed("ten buttons", 1300, 80, 150);
    timed("ten buttons, over them", 1300, 80, 50);
    timed("five buttons", 1400, 80, 150);
    timed("ten not usable", 1500, 80, 150);
    timed("ten labels", 1600, 80, 150);
    timed("ten fields", 1700, 80, 150);
    timed("five lists", 1800, 80, 150);
    timed("ten gadgets", 1900, 80, 150);
    timed("ten buttons and a title", 2000, 80, 150);
    probeEnd();
    return 0;
}
