/*
 * A dialog and an alert shown with no more than 4,000 bytes of the dynamic
 * heap free, so that nothing behind them is saved: as they go, every form
 * shown that they covered is told to draw again, by its handler or, where
 * it does not take the event, by FrmHandleEvent. What the handlers are
 * told, the windows, the clip and the event's words then, with handlers
 * that take the event, do not, or are not there; the screen after, with
 * lines drawn by the program outside its forms' objects; the draw window,
 * its clip and the active form after, and the events queued.
 */

#include "probe.h"
#include "picture.h"

static FormType *under, *between;
static Boolean takes;
static UInt16 called;

static void tell(const Char *what, EventType *e)
{
    Char name[24];
    RectangleType clip;
    UInt16 i;
    Char *p = probeResult;

    StrPrintF(name, "%d %s", called++, what);
    WinGetClip(&clip);
    p = probeNumber(p, WinGetDrawWindow() == (WinHandle) under ? 1 : WinGetDrawWindow() == (WinHandle) between ? 2 : WinGetDrawWindow() == WinGetDisplayWindow() ? 3 : 0);
    *p++ = ' ';
    p = probeNumber(p, FrmGetActiveForm() == under ? 1 : FrmGetActiveForm() == between ? 2 : 0);
    for (i = 0; i < 4; i++) {
        *p++ = ' ';
        p = probeNumber(p, (UInt16) ((Int16 *) &clip)[i]);
    }
    if (e) {
        *p++ = ' ';
        p = probeHex(p, (const UInt8 *) e, 24);
    }
    *p = 0;
    probe("called", name, probeResult);
}

static Boolean handle(const Char *what, EventType *e)
{
    if (e->eType != frmUpdateEvent)
        return false;
    tell(what, e);
    if (takes)
        WinDrawLine(0, 0, 159, 159);
    return takes;
}

static Boolean underHandler(EventType *e)
{
    return handle("under", e);
}

static Boolean betweenHandler(EventType *e)
{
    return handle("between", e);
}

static void fill(MemPtr *held, UInt16 *count)
{
    UInt32 free, most;

    *count = 0;
    for (;;) {
        MemHeapFreeBytes(0, &free, &most);
        if (free <= 3400 || *count == 12)
            break;
        free -= 3200;
        if (free > most)
            free = most;
        if (free > 30000)
            free = 30000;
        held[*count] = MemPtrNew(free);
        if (!held[*count])
            break;
        (*count)++;
    }
}

static void over(const Char *name, UInt16 how)
{
    MemPtr held[12];
    UInt16 count, answer = 0, events = 0;
    EventType e;
    FormType *form = 0;
    Char *p = probeResult;

    WinEraseWindow();
    FrmDrawForm(under);
    if (between) {
        FrmSetActiveForm(between);
        FrmDrawForm(between);
    }
    WinDrawLine(0, 70, 89, 20);
    if (how == 0)
        form = FrmInitForm(2200);
    fill(held, &count);
    if (how == 0) {
        probe("pen", "tap 24 128 after 900", "100");
        answer = FrmDoDialog(form);
    } else if (how == 1) {
        probe("pen", "tap 24 146 after 900", "100");
        answer = FrmAlert(2300);
    }
    while (count)
        MemPtrFree(held[--count]);
    p = probeNumber(p, answer);
    *p++ = ' ';
    probeNumber(p, form ? ((UInt32 *) ((UInt8 *) form + 58))[0] != 0 : 0);
    probe("answered", name, probeResult);
    tell("after", 0);
    picture(name);
    if (form)
        FrmDeleteForm(form);
    p = probeResult;
    *p = 0;
    do {
        EvtGetEvent(&e, 0);
        if (e.eType != nilEvent && e.eType != keyDownEvent && events++ < 12) {
            p = probeNumber(p, e.eType);
            *p++ = ' ';
            *p = 0;
        }
    } while (e.eType != nilEvent);
    probe("events", name, probeResult);
}

static void both(const Char *dialog, const Char *alert, Boolean take)
{
    takes = take;
    over(dialog, 0);
    over(alert, 1);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    under = FrmInitForm(2000);
    FrmSetActiveForm(under);
    both("bare dialog", "bare alert", false);
    FrmSetEventHandler(under, underHandler);
    both("left dialog", "left alert", false);
    both("taken dialog", "taken alert", true);
    between = FrmInitForm(2100);
    FrmSetEventHandler(between, betweenHandler);
    both("two dialog", "two alert", false);
    both("two taken dialog", "two taken alert", true);
    probeEnd();
    return 0;
}
