/*
 * A form's list, ten items and four shown, given lstEnterEvent by
 * LstHandleEvent with the pen put down by the host and moved: on its down
 * arrow and its up arrow, lifted there or off it; on an item, lifted on
 * it, on another, beside the list, below and above it; and held below and
 * above it, where it scrolls. After each what it answers, the first item
 * shown and the selected one, the event queued and the display (picture.h).
 */

#include "probe.h"
#include "picture.h"

static ListType *list;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void pen(const Char *name, const Char *stroke, const Char *length, Int16 x, Int16 y)
{
    EventType event;
    Char *p;
    Int16 px, py;
    Boolean down = false;
    UInt16 i;

    probe("pen", stroke, length);
    for (i = 0; i < 100 && !down; i++) {
        SysTaskDelay(1);
        EvtGetPen(&px, &py, &down);
    }
    MemSet(&event, sizeof event, 0);
    event.eType = lstEnterEvent;
    event.penDown = true;
    event.screenX = x;
    event.screenY = y;
    event.data.lstEnter.listID = 3301;
    event.data.lstEnter.pList = list;
    event.data.lstEnter.selection = 0;
    number("LstHandleEvent", name, LstHandleEvent(list, &event));
    number("top item", name, list->topItem);
    number("selection", name, LstGetSelection(list));
    for (i = 0; i < 10; i++) {
        EvtGetEvent(&event, 5);
        if (event.eType != lstSelectEvent && event.eType != lstExitEvent)
            continue;
        p = probeNumber(probeResult, event.eType);
        *p++ = ' ';
        probeNumber(p, event.eType == lstSelectEvent ? event.data.lstSelect.selection : 0);
        probe("event", name, probeResult);
    }
    picture(name);
    SysTaskDelay(20);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3300);
    FrmSetActiveForm(form);
    list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3301));
    LstSetSelection(list, 1);
    FrmDrawForm(form);
    picture("drawn");

    probeNote("arrows");
    pen("up arrow at the top", "tap 96 54 after 300", "300", 96, 54);
    pen("down arrow", "tap 96 90 after 300", "300", 96, 90);
    pen("down arrow again", "tap 96 90 after 300", "300", 96, 90);
    pen("down arrow at the end", "tap 96 90 after 300", "300", 96, 90);
    pen("up arrow", "tap 96 54 after 300", "300", 96, 54);
    pen("off the arrow", "stroke 96,54 60,70 60,70 after 300", "300", 96, 54);

    probeNote("items");
    pen("item", "tap 60 66 after 300", "300", 60, 66);
    pen("to another", "stroke 60,55 60,80 60,80 after 300", "300", 60, 55);
    pen("beside", "stroke 60,55 130,60 130,60 after 300", "300", 60, 55);
    pen("below, soon", "stroke 60,80 60,80 60,80 60,120 after 300", "300", 60, 80);
    pen("above, soon", "stroke 60,55 60,55 60,55 60,30 after 300", "300", 60, 55);
    pen("beside and back", "stroke 60,55 130,60 60,80 60,80 after 300", "400", 60, 55);
    LstSetSelection(list, 0);

    probeNote("held");
    pen("below", "stroke 60,80 60,120 60,120 60,120 after 300", "1000", 60, 80);
    pen("above", "stroke 60,55 60,30 60,30 60,30 after 300", "1000", 60, 55);

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
