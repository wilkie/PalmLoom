/*
 * What adding an event leaves in D0, with the draw window elsewhere than
 * at the top: FrmGotoForm, FrmPopupForm and EvtAddEventToQueue with the
 * display, a window lower down, a second and an offscreen one drawn in,
 * and a form active or none. Some programs take D0 as an answer.
 */

#include "probe.h"

static UInt32 form_call(UInt16 form, Boolean popup)
{
    UInt32 d0;

    if (popup)
        asm volatile("move.l #0x12345678,%%d0\n\t"
                     "move.w %1,-(%%sp)\n\t"
                     "trap #15\n\t"
                     "dc.w 0xA19C\n\t"
                     "addq.l #2,%%sp\n\t"
                     "move.l %%d0,%0"
                     : "=d"(d0) : "d"(form)
                     : "d0", "d1", "a0", "a1", "memory", "cc");
    else
        asm volatile("move.l #0x12345678,%%d0\n\t"
                     "move.w %1,-(%%sp)\n\t"
                     "trap #15\n\t"
                     "dc.w 0xA19B\n\t"
                     "addq.l #2,%%sp\n\t"
                     "move.l %%d0,%0"
                     : "=d"(d0) : "d"(form)
                     : "d0", "d1", "a0", "a1", "memory", "cc");
    return d0;
}

static UInt32 event_call(EventType *event)
{
    UInt32 d0;

    asm volatile("move.l #0x12345678,%%d0\n\t"
                 "move.l %1,-(%%sp)\n\t"
                 "trap #15\n\t"
                 "dc.w 0xA11B\n\t"
                 "addq.l #4,%%sp\n\t"
                 "move.l %%d0,%0"
                 : "=d"(d0) : "a"(event)
                 : "d0", "d1", "a0", "a1", "memory", "cc");
    return d0;
}

static void left(const Char *name)
{
    EventType event;
    UInt32 d0;
    Char text[40];

    MemSet(&event, sizeof event, 0);
    event.eType = firstUserEvent;
    d0 = form_call(1000, false);
    probeHex(text, (UInt8 *)&d0, 4);
    probe("goto", name, text);
    EvtFlushPenQueue();
    d0 = form_call(1000, true);
    probeHex(text, (UInt8 *)&d0, 4);
    probe("popup", name, text);
    d0 = event_call(&event);
    probeHex(text, (UInt8 *)&d0, 4);
    probe("event", name, text);
    do
        EvtGetEvent(&event, 0);
    while (event.eType != nilEvent);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    RectangleType at;
    WinHandle low, lower, off;
    FormType *form;
    UInt16 error;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    left("the display");
    RctSetRectangle(&at, 20, 31, 60, 40);
    low = WinCreateWindow(&at, simpleFrame, false, false, &error);
    RctSetRectangle(&at, 7, 102, 90, 50);
    lower = WinCreateWindow(&at, simpleFrame, false, false, &error);
    off = WinCreateOffscreenWindow(50, 50, screenFormat, &error);
    WinSetDrawWindow(low);
    left("at 31");
    WinSetDrawWindow(lower);
    left("at 102");
    WinSetDrawWindow(off);
    left("offscreen");
    form = FrmNewForm(1200, "Low", 2, 77, 156, 80, true, 0, 0, 0);
    FrmSetActiveForm(form);
    left("a form at 77");
    WinSetDrawWindow(low);
    left("at 31, a form active");
    WinSetDrawWindow(WinGetDisplayWindow());
    left("the display, a form active");
    probeEnd();
    return 0;
}
