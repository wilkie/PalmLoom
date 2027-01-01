/*
 * Dialogs with a form of the program's up: Find by its button, and the
 * program's own by FrmDoDialog, each ended by a tap: the events left after
 * it. The forms made by FrmNewForm.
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

static FormPtr made(UInt16 id, Coord top, Boolean button)
{
    FormPtr form = FrmNewForm(id, "", 2, top, 156, 158 - top, top != 0, 0, 0, 0);

    if (button)
        CtlNewControl((void **)&form, id + 1, buttonCtl, "OK", 10, 20, 40, 12, 0, 0, true);
    return form;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form, dialog;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = made(1000, 0, false);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    begin("");
    polled("the form drawn", 60, 20, false);
    begin("");
    probe("pen", "tap 146 206 after 500", "200");
    probe("pen", "tap 68 146 after 3000", "200");
    polled("find cancelled", 450, 20, false);
    dialog = made(1100, 60, true);
    begin("");
    probe("pen", "tap 25 86 after 1500", "200");
    number("FrmDoDialog", "", FrmDoDialog(dialog));
    FrmDeleteForm(dialog);
    polled("the dialog done", 300, 20, false);
    dialog = made(1200, 60, true);
    begin("");
    probe("pen", "tap 25 86 after 1500", "200");
    FrmSetActiveForm(dialog);
    FrmDrawForm(dialog);
    number("FrmDoDialog", "", FrmDoDialog(dialog));
    FrmSetActiveForm(form);
    FrmDeleteForm(dialog);
    polled("one active before", 300, 20, false);
    probeEnd();
    return 0;
}
