/*
 * A form's button, check box, two push buttons in a group, selector
 * trigger and repeating button, each with the pen put down on it by the
 * host and held, pictured (picture.h) while it is; slid off, pictured,
 * and lifted there; and slid off, back on, pictured, and lifted. The
 * control's events that follow, in order, their control and what they say;
 * of a repeating button's repeats how many, and the ticks from its enter
 * to its first and from the first to the last.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static FormType *form;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void run(const Char *name, const Char *stroke, const Char *length)
{
    EventType event;
    UInt32 until = TimGetTicks() + 270, entered = 0, first = 0, last = 0;
    Int16 repeats = 0;
    Boolean handled;
    Char *p;

    probe("pen", stroke, length);
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        if (event.eType == ctlEnterEvent)
            entered = TimGetTicks();
        if (event.eType == ctlRepeatEvent) {
            last = TimGetTicks();
            if (!repeats++)
                first = last;
        }
        handled = FrmHandleEvent(form, &event);
        if (event.eType != ctlEnterEvent && event.eType != ctlExitEvent && event.eType != ctlSelectEvent)
            continue;
        p = probeNumber(probeResult, event.eType);
        /* An exit's control is nothing the system sets. */
        if (event.eType != ctlExitEvent) {
            *p++ = ' ';
            p = probeNumber(p, event.data.ctlEnter.controlID);
        }
        if (event.eType == ctlSelectEvent) {
            *p++ = ' ';
            p = probeNumber(p, event.data.ctlSelect.on);
        }
        if (event.eType == ctlEnterEvent) {
            *p++ = ' ';
            probeNumber(p, handled);
        }
        probe("event", name, probeResult);
    }
    if (repeats) {
        number("repeats", name, repeats);
        number("ticks to the first", name, first - entered);
        number("ticks to the last", name, last - first);
    }
}

/* The pen held on a control at a point, then slid to the form's foot. */
static void control(const Char *name, const Char *point)
{
    Char stroke[80], what[40];

    StrCopy(stroke, "stroke ");
    StrCat(stroke, point);
    StrCat(stroke, " ");
    StrCat(stroke, point);
    StrCat(stroke, " 80,140 80,140 after 300");
    StrCopy(what, name);
    StrCat(what, " held");
    pictureLater(what, 450);
    StrCopy(what, name);
    StrCat(what, " off");
    pictureLater(what, 1300);
    StrCopy(what, name);
    StrCat(what, " off, lifted");
    run(what, stroke, "1500");
    picture(what);

    StrCopy(stroke, "stroke ");
    StrCat(stroke, point);
    StrCat(stroke, " 80,140 80,140 ");
    StrCat(stroke, point);
    StrCat(stroke, " ");
    StrCat(stroke, point);
    StrCat(stroke, " after 300");
    StrCopy(what, name);
    StrCat(what, " back");
    pictureLater(what, 2050);
    StrCopy(what, name);
    StrCat(what, " back, lifted");
    run(what, stroke, "1500");
    picture(what);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3500);
    FrmSetActiveForm(form);
    FrmSetControlGroupSelection(form, 1, 3503);
    FrmDrawForm(form);
    picture("drawn");

    control("button", "30,26");
    control("check box", "100,26");
    control("push button", "55,56");
    control("push button on", "55,56");
    control("selector", "110,56");
    control("repeating", "30,86");

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
