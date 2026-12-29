/*
 * Checkboxes, popup triggers and selector triggers, anchored at the left
 * and at the right, a button, a push button and a repeating button, each
 * given by CtlSetLabel a longer label, a shorter, an empty one and none:
 * its bounds after, and the screen by hash (picture.h), lines drawn over
 * it before each to show what is erased. All again not drawn; and the
 * left popup trigger by popSelectEvents of items of its list and past it.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;

static void lines(void)
{
    Coord y;

    for (y = 17; y < 160; y += 3)
        WinDrawLine(0, y, 159, y);
}

static void say(const Char *what, UInt16 id)
{
    RectangleType r;
    Char *p;

    FrmGetObjectBounds(form, FrmGetObjectIndex(form, id), &r);
    p = probeNumber(probeResult, r.topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, r.topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, r.extent.x);
    *p++ = ' ';
    p = probeNumber(p, r.extent.y);
    *p = 0;
    probe("bounds", what, probeResult);
}

static void named(Char *to, const Char *how, UInt16 id, const Char *label)
{
    StrCopy(to, how);
    StrCat(to, " ");
    StrIToA(to + StrLen(to), id);
    StrCat(to, " ");
    StrCat(to, label ? label : "none");
}

static void each(const Char *how, const Char *label, Boolean seen)
{
    UInt16 id;
    Char what[60];

    if (seen)
        lines();
    for (id = 3901; id <= 3909; id++) {
        CtlSetLabel(FrmGetObjectPtr(form, FrmGetObjectIndex(form, id)), label);
        named(what, how, id, label);
        say(what, id);
        if (seen)
            picture(what);
    }
}

static void pop(UInt16 id, Int16 item, const Char *what)
{
    EventType event;

    MemSet(&event, sizeof event, 0);
    event.eType = popSelectEvent;
    event.data.popSelect.controlID = id;
    event.data.popSelect.controlP = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
    event.data.popSelect.listID = 3910;
    event.data.popSelect.listP = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3910));
    event.data.popSelect.selection = item;
    lines();
    probe("FrmHandleEvent", what, FrmHandleEvent(form, &event) ? "handled" : "not");
    say(what, id);
    picture(what);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3900);
    FrmSetActiveForm(form);
    each("before", "Longer label", false);
    each("before", "Check", false);
    FrmDrawForm(form);
    picture("drawn");
    each("drawn", "Longer label", true);
    each("drawn", "Ab", true);
    each("drawn", "", true);
    each("drawn", "Words", true);
    each("drawn", NULL, true);
    each("drawn", "Back", true);
    pop(3903, 1, "second");
    pop(3904, 0, "first");
    pop(3903, 2, "past the list");
    pop(3904, 7, "past the list, at the right");
    pop(3903, -1, "of -1");
    pop(3903, 0, "first again");
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
