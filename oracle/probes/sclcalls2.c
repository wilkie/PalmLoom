/*
 * 60 scroll bar calls in a pseudo-random order, seed 1, on three
 * bars: values set and read, drawn, hidden and shown, and events given
 * them, a pen down on them and off, and the enter event it sends, the pen
 * up by then. After each the values, the attributes, the pen's place in
 * the car, the last event the bar sent; and the screen by hash
 * (picture.h).
 */

#include "probe.h"
#include "picture.h"

static UInt32 seed = 1UL;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static const Int16 sizes[] = { 0, 1, 7, 10, 33, 120, 999, 30000 };
    static Char args[60];
    FormType *form;
    UInt16 step;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(4000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    for (step = 0; step < 60; step++) {
        UInt16 which = any(3), call = any(16), tries;
        UInt16 index = FrmGetObjectIndex(form, 4001 + which);
        ScrollBarType *bar = FrmGetObjectPtr(form, index);
        Int16 low = sizes[any(5)] - any(20), high = low + any(sizes[any(8)] + 1);
        Int16 value = low + any(high - low + 1), page = any(40);
        Int16 now, least, last, by;
        const Char *name;
        EventType event;
        RectangleType box;
        Int32 answer = -1;
        UInt16 attr;
        Char *p = args;

        p = next(p, step);
        p = next(p, which);
        MemSet(&event, sizeof event, 0);
        FrmGetObjectBounds(form, index, &box);
        switch (call) {
        case 0: case 1: case 2: case 3: case 4:
            name = "SclSetScrollBar";
            p = next(p, value);
            p = next(p, low);
            p = next(p, high);
            next(p, page);
            SclSetScrollBar(bar, value, low, high, page);
            break;
        case 5: case 6:
            name = "SclDrawScrollBar";
            SclDrawScrollBar(bar);
            break;
        case 7:
            name = "FrmHideObject";
            FrmHideObject(form, index);
            break;
        case 8: case 9:
            name = "FrmShowObject";
            FrmShowObject(form, index);
            break;
        case 10:
            name = "FrmDrawForm";
            FrmDrawForm(form);
            break;
        default:
            name = "penDownEvent";
            event.eType = penDownEvent;
            event.penDown = true;
            event.screenX = box.topLeft.x + any(box.extent.x + 2);
            event.screenY = box.topLeft.y + any(box.extent.y + 2);
            p = next(p, event.screenX);
            next(p, event.screenY);
            answer = call & 1 ? SclHandleEvent(bar, &event) : FrmHandleEvent(form, &event);
        }
        p = next(probeResult, answer);
        for (tries = 0; tries < 6; tries++) {
            EvtGetEvent(&event, 0);
            if (event.eType >= sclEnterEvent && event.eType <= sclRepeatEvent) {
                p = next(p, event.eType);
                p = next(p, event.data.sclExit.scrollBarID);
                if (event.eType != sclEnterEvent) {
                    p = next(p, event.data.sclExit.value);
                    p = next(p, event.data.sclExit.newValue);
                }
                FrmHandleEvent(form, &event);
            }
        }
        SclGetScrollBar(bar, &now, &least, &last, &by);
        p = next(p, now);
        p = next(p, least);
        p = next(p, last);
        p = next(p, by);
        MemMove(&attr, &bar->attr, 2);
        p = next(p, attr);
        next(p, bar->penPosInCar);
        probe(name, args, probeResult);
        picture(args);
    }
    probeEnd();
    return 0;
}
