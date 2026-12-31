/*
 * 8 forms of nine controls each, their kind, frame, font, anchor, size,
 * label, group and state made in a pseudo-random order, seed 1, by
 * a script: each drawn, and then given 5 changes: a value, a
 * label, enabled, usable, hidden, shown, drawn, erased, hit, a group's
 * selection, other bounds. After each the control's bounds, value and
 * whether it is enabled; and the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static UInt16 step;
static Char labelled[12];

static const Char *const labels[] = {"Other", "", "Rather a long one"};

static void state(const Char *what, UInt16 id)
{
    ControlType *c = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
    RectangleType r;
    Char *p;
    Char name[24];

    FrmGetObjectBounds(form, FrmGetObjectIndex(form, id), &r);
    p = probeNumber(probeResult, r.topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, r.topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, r.extent.x);
    *p++ = ' ';
    p = probeNumber(p, r.extent.y);
    *p++ = ' ';
    p = probeNumber(p, CtlGetValue(c));
    *p++ = ' ';
    probeNumber(p, CtlEnabled(c));
    StrPrintF(name, "%d %s %d", step++, what, id);
    probe("control", name, probeResult);
    picture(name);
}

static void change(UInt16 id, const Char *what, Int16 arg)
{
    UInt16 index = FrmGetObjectIndex(form, id);
    ControlType *c = FrmGetObjectPtr(form, index);
    EventType e;

    switch (what[0]) {
    case 'v':
        CtlSetValue(c, arg);
        break;
    case 'l':
        CtlSetLabel(c, labels[arg]);
        break;
    case 'e':
        if (what[1] == 'n')
            CtlSetEnabled(c, arg);
        else
            CtlEraseControl(c);
        break;
    case 'u':
        CtlSetUsable(c, arg);
        break;
    case 'h':
        if (what[2] == 'd')
            FrmHideObject(form, index);
        else
            CtlHitControl(c);
        break;
    case 's':
        FrmShowObject(form, index);
        break;
    case 'd':
        CtlDrawControl(c);
        break;
    case 'g':
        FrmSetControlGroupSelection(form, 1, id);
        break;
    case 'b': {
        RectangleType r;

        FrmGetObjectBounds(form, index, &r);
        r.extent.x = arg / 100;
        r.extent.y = arg % 100;
        FrmSetObjectBounds(form, index, &r);
        CtlDrawControl(c);
        break;
    }
    }
    do
        EvtGetEvent(&e, 0);
    while (e.eType != nilEvent);
    state(what, id);
}

static void open(UInt16 id)
{
    UInt16 i;

    form = FrmInitForm(id);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    for (i = 1; i < 10; i++) {
        ControlType *c = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id + i));
        RectangleType r;
        Char *p;

        FrmGetObjectBounds(form, FrmGetObjectIndex(form, id + i), &r);
        p = probeNumber(probeResult, r.extent.x);
        *p++ = ' ';
        p = probeNumber(p, r.extent.y);
        *p++ = ' ';
        probeNumber(p, CtlGetValue(c));
        probeNumber(labelled, id + i);
        probe("made", labelled, probeResult);
    }
    probeNumber(labelled, id);
    picture(labelled);
}

static void leave(void)
{
    FrmEraseForm(form);
    FrmDeleteForm(form);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    open(2000);
    change(2007, "hide", 0);
    change(2009, "erase", 2);
    change(2006, "draw", 2);
    change(2001, "enable", 0);
    change(2009, "hit", 0);
    leave();
    open(2100);
    change(2109, "draw", 2);
    change(2104, "value", 0);
    change(2102, "label", 0);
    change(2103, "erase", 0);
    change(2105, "hide", 2);
    leave();
    open(2200);
    change(2205, "erase", 0);
    change(2202, "value", 0);
    change(2205, "hide", 1);
    change(2208, "label", 0);
    change(2209, "hide", 0);
    leave();
    open(2300);
    change(2305, "bounds", 1413);
    change(2302, "draw", 0);
    change(2307, "show", 1);
    change(2303, "hide", 1);
    change(2303, "hit", 1);
    leave();
    open(2400);
    change(2405, "draw", 0);
    change(2408, "erase", 0);
    change(2405, "erase", 0);
    change(2407, "value", 1);
    change(2402, "group", 1);
    leave();
    open(2500);
    change(2508, "hide", 1);
    change(2505, "enable", 1);
    change(2503, "group", 0);
    change(2501, "value", 1);
    change(2503, "group", 0);
    leave();
    open(2600);
    change(2607, "hide", 0);
    change(2602, "value", 1);
    change(2609, "hide", 1);
    change(2605, "hide", 1);
    change(2605, "hide", 2);
    leave();
    open(2700);
    change(2703, "erase", 0);
    change(2705, "group", 0);
    change(2707, "bounds", 1120);
    change(2707, "show", 1);
    change(2701, "value", 0);
    leave();

    probeEnd();
    return 0;
}
