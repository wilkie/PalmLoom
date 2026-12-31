/*
 * Keys the host types while LstPopupList waits, asleep, so that they are
 * queued only as what ends the wait is taken; then a tap on the
 * silkscreen's Menu, on its Find, in the writing area and then beside the
 * list, or beside it alone. What the list answers, its selection, and the
 * events the program gets after.
 */

#include "probe.h"

static FormType *form;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void pop(const Char *name, UInt16 id, const Char *type, const Char *tap, const Char *then)
{
    ListType *list = (ListType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
    EventType e;
    Int16 quiet = 0, i;
    Char *p;

    probeNote(name);
    LstSetSelection(list, 1);
    LstSetTopItem(list, 1);
    EvtFlushPenQueue();
    EvtFlushKeyQueue();
    probe("key", type, "0");
    probe("pen", tap, "200");
    if (then)
        probe("pen", then, "200");
    number("LstPopupList", name, LstPopupList(list));
    number("selection", name, LstGetSelection(list));
    for (i = 0; i < 200 && quiet < 12; i++) {
        EvtGetEvent(&e, 5);
        if (e.eType == nilEvent) {
            quiet++;
            continue;
        }
        quiet = 0;
        if (e.eType != keyDownEvent && e.eType != penDownEvent && e.eType != penUpEvent)
            continue;
        p = probeNumber(probeResult, e.eType);
        *p++ = ' ';
        probeNumber(p, e.eType == keyDownEvent ? e.data.keyDown.chr : e.screenY);
        probe("event", name, probeResult);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(3820);
    FrmSetActiveForm(form);
    FrmDrawForm(form);

    pop("plain, Menu", 3822, "type Hi after 300", "tap 14 206 after 900", 0);
    pop("search, Menu, none so", 3821, "type Hi after 300", "tap 14 206 after 900", 0);
    pop("search, Menu, one so", 3821, "type f after 300", "tap 14 206 after 900", 0);
    pop("plain, Find", 3822, "type Hi after 300", "tap 147 206 after 900", 0);
    pop("plain, beside", 3822, "type Hi after 300", "tap 10 120 after 900", 0);
    pop("search, beside", 3821, "type f after 300", "tap 10 120 after 900", 0);
    pop("plain, written in", 3822, "type Hi after 300", "tap 60 190 after 900", "tap 10 120 after 1800");
    pop("typed after", 3822, "type Hi after 1000", "tap 14 206 after 900", 0);

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
