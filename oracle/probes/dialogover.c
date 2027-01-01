/*
 * A program's own dialog whose handler has an alert, the Tips, Graffiti Help,
 * the keyboard and Set Date over it: the dialog after, and the events left.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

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

static void __attribute__((unused)) begin(const Char *args)
{
    EvtFlushPenQueue();
    EvtFlushKeyQueue();
    since = TimGetTicks();
    (void)args;
}

static void __attribute__((unused)) polled(const Char *args, UInt16 ticks, Int32 timeout, Boolean moves)
{
    EventType e;

    while (TimGetTicks() - since < ticks) {
        EvtGetEvent(&e, timeout);
        if (e.eType != nilEvent && (moves || e.eType != penMoveEvent))
            told(args, &e);
        SysHandleEvent(&e);
    }
}

static void __attribute__((unused)) set(UInt16 seconds)
{
    UInt16 card;
    LocalID self;
    UInt32 now = TimGetSeconds();

    SysCurAppDatabase(&card, &self);
    FtrSet('PrbD', 6, 0);
    FtrSet('PrbD', 7, 0);
    while (TimGetSeconds() == now)
        ;
    begin("");
    AlmSetAlarm(0, self, 1, TimGetSeconds() + seconds, false);
}

static void __attribute__((unused)) went(const Char *args)
{
    UInt32 n, at;
    UInt16 i;

    for (i = 6; i < 8; i++) {
        n = at = 0;
        FtrGet('PrbD', i, &n);
        FtrGet('PrbD', i + 10, &at);
        number(i == 6 ? "triggered" : "displayed", args, n);
        if (n)
            number(i == 6 ? "triggered, fifths after" : "displayed, fifths after", args, (at - since + 10) / 20);
    }
}

static void __attribute__((unused)) form_polled(const Char *args, UInt16 ticks)
{
    EventType e;
    Err err;

    while (TimGetTicks() - since < ticks) {
        EvtGetEvent(&e, 20);
        if (e.eType != nilEvent && e.eType != penMoveEvent)
            told(args, &e);
        if (!SysHandleEvent(&e) && !MenuHandleEvent(0, &e, &err))
            FrmHandleEvent(FrmGetActiveForm(), &e);
    }
}

static Int16 month = 1, day = 1, year = 1998;

/* The dialog's buttons, each with something of the system's over it. */
static Boolean over(EventPtr e)
{
    if (e->eType != ctlSelectEvent)
        return false;
    switch (e->data.ctlSelect.controlID) {
    case 1311:
        number("FrmAlert", "", FrmAlert(1200));
        return true;
    case 1312:
        FrmHelp(1712);
        return true;
    case 1313:
        SysGraffitiReferenceDialog(referenceDefault);
        return true;
    case 1314:
        SysKeyboardDialog(kbdDefault);
        return true;
    case 1315:
        number("SelectDay", "", SelectDay(selectDayByDay, &month, &day, &year, "Set Date"));
        return true;
    }
    return false;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form, dialog;
    UInt16 i;

    if (cmd == sysAppLaunchCmdAlarmTriggered || cmd == sysAppLaunchCmdDisplayAlarm) {
        UInt32 n = 0;

        FtrGet('PrbD', cmd, &n);
        FtrSet('PrbD', cmd, n + 1);
        FtrSet('PrbD', cmd + 10, TimGetTicks());
        if (cmd == sysAppLaunchCmdDisplayAlarm)
            FrmAlert(1200);
        return 0;
    }
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    begin("");
    form_polled("form", 40);
    for (i = 0; i < 5; i++) {
        static const Char *const names[] = {"alert", "tips", "graffiti", "keyboard", "day"};
        static const Char *const opens[] = {"tap 20 86 after 1100", "tap 60 86 after 1100", "tap 100 86 after 1100", "tap 20 106 after 1100", "tap 60 106 after 1100"};
        static const Char *const ends[] = {"tap 20 147 after 3100", "tap 20 147 after 3100", "tap 25 150 after 3100", "tap 22 150 after 3100", "tap 80 100 after 3100"};
        static const Char *const pictures[] = {"alert over", "tips over", "graffiti over", "keyboard over", "day over"};
        static const Char *const backs[] = {"alert gone", "tips gone", "graffiti gone", "keyboard gone", "day gone"};

        dialog = FrmInitForm(1300);
        FrmSetEventHandler(dialog, over);
        FrmSetFocus(dialog, FrmGetObjectIndex(dialog, 1301));
        begin("");
        probe("pen", opens[i], "200");
        pictureLater(pictures[i], 2500);
        probe("pen", ends[i], "200");
        pictureLater(backs[i], 4300);
        probe("pen", "tap 20 142 after 5100", "200");
        number("FrmDoDialog", names[i], FrmDoDialog(dialog));
        FrmDeleteForm(dialog);
        form_polled(names[i], 660);
    }
    picture("at the end");
    probeEnd();
    return 0;
}
