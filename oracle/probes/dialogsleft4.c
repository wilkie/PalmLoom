/*
 * More of the system's dialogs with a form up, each ended by a tap: the events
 * left the program after it.
 */

#include "probe.h"

static UInt32 since;

static void __attribute__((unused)) number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* An event but for nil ones, and the fifth of a second it came in. */
static void told(const Char *args, EventType *e)
{
    Char *p = probeNumber(probeResult, e->eType);

    *p++ = ' ';
    if (e->eType == keyDownEvent) {
        p = probeNumber(p, e->data.keyDown.chr);
        *p++ = ' ';
        p = probeNumber(p, e->data.keyDown.modifiers);
    } else if (e->eType == appStopEvent) {
        StrCopy(p, "stop");
        p += 4;
    } else {
        p = probeNumber(p, e->screenX);
        *p++ = ' ';
        p = probeNumber(p, e->screenY);
    }
    StrCopy(p, " at ");
    probeNumber(p + 4, (TimGetTicks() - since + 10) / 20);
    probe("event", args, probeResult);
}

static void begin(const Char *args)
{
    EvtFlushPenQueue();
    EvtFlushKeyQueue();
    since = TimGetTicks();
    (void)args;
}

static void polled(const Char *args, UInt16 ticks, Int32 timeout, Boolean moves)
{
    EventType e;

    while (TimGetTicks() - since < ticks) {
        EvtGetEvent(&e, timeout);
        if (e.eType != nilEvent && (moves || e.eType != penMoveEvent))
            told(args, &e);
        SysHandleEvent(&e);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    TimeType start, end;
    FormPtr form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    begin("");
    polled("form", 60, 20, false);
    start.hours = 9;
    start.minutes = 0;
    end.hours = 10;
    end.minutes = 0;
    begin("");
    probe("pen", "tap 20 147 after 2100", "200");
    number("SelectTimeV33", "", SelectTimeV33(&start, &end, false, "Set Time", 8));
    polled("time", 350, 20, false);
    begin("");
    probe("pen", "tap 80 145 after 2100", "200");
    AbtShowAbout('memo');
    polled("about", 350, 20, false);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1100));
    begin("");
    probe("pen", "tap 22 150 after 2100", "200");
    SysKeyboardDialog(kbdDefault);
    polled("keyboard", 350, 20, false);
    begin("");
    probe("pen", "tap 126 153 after 2100", "200");
    PhoneNumberLookup(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1100)));
    polled("lookup", 350, 20, false);
    probeEnd();
    return 0;
}
