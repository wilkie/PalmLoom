/*
 * A form whose handler, told of a tap, returns to the form before it,
 * which deletes the form, and says the tap not handled, as Ship does:
 * the events after it, and the display. Tapped where it has nothing, and
 * then, again popped up, on its title; and a modal one the same.
 */

#include "probe.h"
#include "picture.h"

static Boolean before(EventPtr event)
{
    return false;
}

static Boolean popped(EventPtr event)
{
    if (event->eType == penDownEvent) {
        FrmReturnToForm(1000);
        return false;
    }
    return false;
}

static void turn(UInt16 id, const Char *pen, const Char *name)
{
    FormPtr form;
    EventType event;
    UInt32 until;
    Char *p;

    form = FrmInitForm(id);
    FrmSetEventHandler(form, popped);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    probe("pen", pen, "100");
    until = TimGetTicks() + 120;
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 10);
        if (event.eType != nilEvent && event.eType != penMoveEvent) {
            p = probeNumber(probeResult, event.eType);
            *p++ = ' ';
            p = probeNumber(p, event.data.frmTitleEnter.formID);
            if (event.eType == frmTitleEnterEvent || event.eType == frmTitleSelectEvent)
                probe("event", name, probeResult);
            else {
                probeNumber(probeResult, event.eType);
                probe("event", name, probeResult);
            }
        }
        if (SysHandleEvent(&event))
            continue;
        if (event.eType == penDownEvent) {
            probeNumber(probeResult, FrmDispatchEvent(&event));
            probe("handled", name, probeResult);
            probeNumber(probeResult, FrmGetActiveFormID());
            probe("active", name, probeResult);
        } else
            FrmDispatchEvent(&event);
    }
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetEventHandler(form, before);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    turn(1001, "tap 80 100 after 300", "body");
    turn(1001, "tap 20 6 after 300", "title");
    turn(1002, "tap 80 110 after 300", "modal's body");
    turn(1002, "tap 12 47 after 300", "modal's title");
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
