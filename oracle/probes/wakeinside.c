/*
 * EvtWakeup, and a wait of the system's own before the program's next:
 *
 * * an alert, tapped away;
 * * a popup list, an item tapped; a button of a form, tapped;
 * * a menu opened and tapped off;
 * * FrmDoDialog's, by a key.
 *
 * After each, a tap in an empty place: the events given, a nilEvent first or
 * not.
 */

#include "probe.h"

static void quiet(void)
{
    EventType event;

    do
        EvtGetEvent(&event, 20);
    while (event.eType != nilEvent);
}

static void events(const Char *name, Int16 count)
{
    EventType event;
    Char args[40];
    Int16 i;

    for (i = 0; i < count; i++) {
        EvtGetEvent(&event, 300);
        StrPrintF(args, "%s #%d", name, i);
        probeNumber(probeResult, event.eType);
        probe("event", args, probeResult);
    }
}

/* All events given to the system and the form for a while, a wait under way
   in them. */
static void handled(const Char *name, Int16 count)
{
    EventType event;
    Char args[40];
    UInt16 error;
    Int16 i;

    for (i = 0; i < count; i++) {
        EvtGetEvent(&event, 150);
        StrPrintF(args, "%s, handled #%d", name, i);
        probeNumber(probeResult, event.eType);
        probe("event", args, probeResult);
        if (!SysHandleEvent(&event) && !MenuHandleEvent(NULL, &event, &error))
            FrmHandleEvent(FrmGetActiveForm(), &event);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    ListType *list;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FrmSetMenu(form, 1000);
    quiet();

    EvtWakeup();
    probe("pen", "tap 60 60 after 500", "100");
    events("no wait", 3);
    quiet();

    EvtWakeup();
    probe("pen", "tap 24 142 after 800", "100");
    FrmAlert(1000);
    probe("pen", "tap 60 60 after 800", "100");
    events("alert", 4);
    quiet();

    list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1100));
    EvtWakeup();
    probe("pen", "tap 100 48 after 800", "100");
    LstPopupList(list);
    probe("pen", "tap 60 60 after 800", "100");
    events("list", 4);
    quiet();

    probe("pen", "tap 30 130 after 500", "600");
    handled("button", 1);
    EvtWakeup();
    handled("button, woken", 3);
    quiet();

    EvtWakeup();
    probe("pen", "tap 14 206 after 500", "100");
    probe("pen", "tap 60 140 after 1500", "100");
    handled("menu", 6);
    probe("pen", "tap 60 60 after 800", "100");
    events("after the menu", 3);
    probeEnd();
    return 0;
}
