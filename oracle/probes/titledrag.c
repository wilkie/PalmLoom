/*
 * The pen on a form's title: the events of it, frmTitleEnterEvent and
 * frmTitleSelectEvent, and nothing for the pen's own. On a form of the
 * whole screen, its title tapped; the pen dragged off it; off it and back;
 * onto it. On a modal form, 40 rows down: taps at its title's top row, the
 * next, the last of a line of the standard font, the one after, and at its
 * right; dragged off, and off and back; then with the large font set, the
 * row after the standard font's line.
 */

#include "probe.h"

static void ask(Int16 x, Int16 y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    StrCopy(p, " after ");
    probeNumber(p + 7, after);
    probe("pen", args, "200");
}

static void stroke(const Char *points, Int32 after)
{
    Char args[80];

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("pen", args, "1000");
}

/* Takes events for so many ticks, recording the title's after the pen's. */
static void events(const Char *name, UInt32 ticks)
{
    EventType e;
    Char args[40];
    Int16 pens = 0;
    Boolean handled;
    UInt32 until = TimGetTicks() + ticks;

    while (TimGetTicks() < until) {
        EvtGetEvent(&e, 10);
        if (e.eType == penDownEvent)
            pens++;
        handled = FrmHandleEvent(FrmGetActiveForm(), &e);
        if (e.eType != penDownEvent && e.eType != frmTitleEnterEvent
            && e.eType != frmTitleSelectEvent)
            continue;
        StrCopy(args, name);
        StrCat(args, " ");
        probeNumber(args + StrLen(args), pens);
        StrCat(args, e.eType == penDownEvent ? " down"
               : e.eType == frmTitleEnterEvent ? " enter" : " select");
        probeNumber(probeResult, handled);
        probe("handled", args, probeResult);
    }
}

static FormType *shown(UInt16 id)
{
    FormType *form = FrmInitForm(id);

    FrmSetActiveForm(form);
    FrmDrawForm(form);
    return form;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *plain, *modal;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    plain = shown(1300);
    ask(12, 6, 500);
    stroke("12,6 40,60", 1200);
    stroke("12,6 40,60 12,6", 2700);
    stroke("40,60 12,6", 4200);
    events("plain", 600);

    modal = shown(1301);
    ask(80, 40, 500);
    ask(80, 42, 1200);
    ask(80, 51, 1900);
    ask(80, 53, 2600);
    ask(150, 42, 3300);
    stroke("80,45 80,90", 4000);
    stroke("80,45 80,90 80,45", 5500);
    events("modal", 720);
    FntSetFont(largeFont);
    ask(80, 53, 500);
    events("large", 130);
    FntSetFont(stdFont);

    FrmEraseForm(modal);
    FrmDeleteForm(modal);
    FrmEraseForm(plain);
    FrmDeleteForm(plain);
    probeEnd();
    return 0;
}
