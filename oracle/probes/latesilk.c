/*
 * Taps a program comes to late, its events taken only after a time busy, as
 * a game drawing its board does. SysHandleEvent, given the pen down below
 * the display, waits for the pen to be up as it is now, whichever tap that
 * is; and a menu's title, opened, finds the pen where the last tap was.
 * Under each, the taps, the busy time, and then each event, whether
 * SysHandleEvent or MenuHandleEvent took it, whether that took more than
 * six ticks, and whether the pen is down after.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;

static void pen(const Char *args, const Char *held)
{
    probe("pen", args, held);
}

static void busy(const Char *name, UInt32 ticks)
{
    UInt32 until = TimGetTicks() + ticks, start;
    EventType e;
    Int16 quiet = 0, i, x, y;
    Boolean down, system, menu;
    UInt16 error;
    Char *p;

    while (TimGetTicks() < until)
        ;
    for (i = 0; i < 300 && quiet < 12; i++) {
        EvtGetEvent(&e, 5);
        if (e.eType == nilEvent) {
            quiet++;
            continue;
        }
        quiet = 0;
        start = TimGetTicks();
        system = SysHandleEvent(&e);
        menu = !system && MenuHandleEvent(0, &e, &error);
        start = TimGetTicks() - start;
        if (!system && !menu)
            FrmHandleEvent(form, &e);
        EvtGetPen(&x, &y, &down);
        if (e.eType == penMoveEvent || e.eType == winEnterEvent || e.eType == winExitEvent)
            continue;
        p = probeNumber(probeResult, e.eType);
        *p++ = ' ';
        *p++ = system ? 'S' : menu ? 'M' : '-';
        *p++ = ' ';
        *p++ = start > 12 ? 'W' : '-';
        *p++ = down ? 'D' : '-';
        *p++ = ' ';
        p = probeNumber(p, e.eType == keyDownEvent ? e.data.keyDown.chr
            : e.eType == menuEvent ? e.data.menu.itemID : e.screenY);
        *p = 0;
        probe("event", name, probeResult);
    }
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2140);
    FrmSetActiveForm(form);
    FrmDrawForm(form);

    probeNote("menu, title, item held");
    pen("tap 14 206 after 100", "150");
    pen("tap 50 6 after 700", "150");
    pen("tap 60 30 after 1300", "900");
    busy("item held", 150);

    probeNote("menu, title, item lifted");
    pen("tap 14 206 after 100", "150");
    pen("tap 50 6 after 700", "150");
    pen("tap 60 30 after 1300", "150");
    busy("item lifted", 200);

    probeNote("menu, title, then away");
    pen("tap 14 206 after 100", "150");
    pen("tap 50 6 after 700", "150");
    pen("tap 100 120 after 1300", "150");
    busy("away", 200);

    probeNote("menu, then the display held");
    pen("tap 14 206 after 100", "150");
    pen("tap 100 120 after 700", "900");
    busy("display held", 100);

    probeNote("the writing area, then the display held");
    pen("tap 60 200 after 100", "150");
    pen("tap 100 120 after 700", "900");
    busy("writing", 100);

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
