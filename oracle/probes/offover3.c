/*
 * The auto-off time passing over Set Date and About; on again by the first
 * hard button.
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
    probeNumber(p + 4, (TimGetTicks() - since + 5) / 20);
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
            number(i == 6 ? "triggered, fifths after" : "displayed, fifths after", args, (at - since + 5) / 20);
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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;
    Int16 month = 1, day = 1, year = 1998;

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
    PrefSetPreference(prefHard1CharAppCreator, 'Prob');
    begin("");
    form_polled("form", 40);
    begin("");
    SysSetAutoOffTime(4);
    EvtResetAutoOffTimer();
    probe("button", "press 1 after 8000", "300");
    pictureLater("day", 9800);
    probe("pen", "tap 80 100 after 10500", "200");
    number("SelectDay", "", SelectDay(selectDayByDay, &month, &day, &year, "Set Date"));
    form_polled("day", 1250);
    begin("");
    SysSetAutoOffTime(4);
    EvtResetAutoOffTimer();
    probe("button", "press 1 after 8100", "300");
    pictureLater("about", 9800);
    probe("pen", "tap 80 145 after 10600", "200");
    AbtShowAbout('memo');
    form_polled("about", 1250);
    picture("at the end");
    probeEnd();
    return 0;
}
