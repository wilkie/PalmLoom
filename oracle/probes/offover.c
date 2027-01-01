/*
 * The auto-off time passing with a menu open and a list popped up; on again
 * by the first hard button.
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
    } else if (e->eType == appStopEvent || e->eType == menuEvent) {
        StrCopy(p, "none");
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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    PrefSetPreference(prefHard1CharAppCreator, 'Prob');
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    begin("");
    form_polled("form", 40);
    begin("");
    SysSetAutoOffTime(4);
    EvtResetAutoOffTimer();
    probe("pen", "tap 14 206 after 800", "200");
    probe("button", "press 1 after 8000", "300");
    pictureLater("menu", 9800);
    probe("pen", "tap 20 20 after 10500", "200");
    form_polled("menu", 1250);
    begin("");
    SysSetAutoOffTime(4);
    EvtResetAutoOffTimer();
    probe("button", "press 1 after 8000", "300");
    pictureLater("list", 9800);
    probe("pen", "tap 110 76 after 10500", "200");
    number("LstPopupList", "list", LstPopupList(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1101))));
    form_polled("list", 1250);
    picture("at the end");
    probeEnd();
    return 0;
}
