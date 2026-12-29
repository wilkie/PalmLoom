/*
 * Events queued before the system waits for the pen itself: a form asked
 * for by FrmPopupForm, an event of the program's own and a key, then a
 * list popped up, an alert, and a dialog, each tapped away; and which of
 * them EvtGetEvent gives after, as Add Assistant asks for a form as its
 * trigger's list pops up.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void queue(void)
{
    EventType event;

    FrmPopupForm(1001);
    MemSet(&event, sizeof(event), 0);
    event.eType = firstUserEvent + 5;
    EvtAddEventToQueue(&event);
    EvtEnqueueKey('q', 0, 0);
}

static void left(const Char *name)
{
    EventType event;
    UInt32 until = TimGetTicks() + 60;

    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 10);
        if (event.eType == nilEvent || event.eType == penMoveEvent)
            continue;
        number("event", name, event.eType);
    }
    probe("done", name, "");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form, dialog;
    ListPtr list;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1101));
    left("before");

    queue();
    probe("pen", "tap 40 45 after 500", "100");
    number("LstPopupList", "", LstPopupList(list));
    left("list");

    queue();
    probe("pen", "tap 150 20 after 500", "100");
    number("LstPopupList", "off it", LstPopupList(list));
    left("list, off it");

    queue();
    probe("pen", "tap 25 145 after 500", "100");
    number("FrmAlert", "", FrmAlert(1200));
    left("alert");

    queue();
    dialog = FrmInitForm(1002);
    probe("pen", "tap 25 140 after 500", "100");
    number("FrmDoDialog", "", FrmDoDialog(dialog));
    FrmDeleteForm(dialog);
    left("dialog");
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
