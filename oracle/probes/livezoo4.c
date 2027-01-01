/*
 * A program of five forms, two large and three small, made in a
 * pseudo-random order, seed 4, run by an event loop: 45 steps, each a
 * form gone to, popped up over the others, returned from to the last or to
 * one named, asked to be drawn again, all saved or all closed, its menu
 * changed or its bar opened, tapped or taken away, a tap anywhere, keys
 * typed, or an alert or a dialog opened by its handler. Each record is the step; the
 * events that came, of windows by their forms, and what each form's
 * handler was given, in brackets; the active form, and the screen by hash
 * (picture.h).
 */

#include "probe.h"
#include "picture.h"

#define FORMS 5

static UInt32 seed = 4UL;
static Boolean there[FORMS];
static UInt16 drawnSo;
static const UInt8 field[FORMS] = { 1, 0, 1, 1, 1 };
/* What the handler is to open at the next ctlRepeatEvent. */
static UInt16 opens;
static Char seen[240];
static Char *end = seen;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static void put(Int32 n)
{
    if (end < seen + 200) {
        end = probeNumber(end, n);
        *end++ = ' ';
        *end = 0;
    }
}

static void ask(Int16 x, Int16 y, UInt16 after, UInt16 hold)
{
    Char args[40], ms[8];

    StrPrintF(args, "tap %d %d after %d", x, y, after);
    probeNumber(ms, hold);
    probe("pen", args, ms);
}

static void type(UInt16 n)
{
    static const Char keys[] = "abWi .
";

    for (; n; n--)
        EvtEnqueueKey((UInt8)keys[any(sizeof keys - 1)], 0, 0);
}

static void focus(FormType *form)
{
    UInt16 id = FrmGetFormId(form);

    if (field[(id - 2000) / 100])
        FrmSetFocus(form, FrmGetObjectIndex(form, id + 9));
}

/* By a form's handler, over whatever is open: a tap ends either. */
static void opened(void)
{
    if (opens == 1) {
        ask(20, 146, 600, 100);
        put(FrmAlert(1200));
    } else {
        FormType *over = FrmInitForm(2600);

        type(3);
        ask(20, 76 + 29, 500, 100);
        ask(20, 146, 1000, 100);
        put(FrmDoDialog(over));
        put(CtlGetValue(FrmGetObjectPtr(over, FrmGetObjectIndex(over, 2603))));
        put(FldGetTextLength(FrmGetObjectPtr(over, FrmGetObjectIndex(over, 2609))));
        FrmDeleteForm(over);
    }
}

/* A window's form, or that it is none of theirs. */
static Int16 whose(WinHandle window)
{
    Int16 i;

    if (!window)
        return 0;
    for (i = 0; i < FORMS; i++)
        if (there[i] && FrmGetWindowHandle(FrmGetFormPtr(2000 + 100 * i)) == window)
            return 2000 + 100 * i;
    return 1;
}

static Boolean handled(EventType *e)
{
    FormType *form = FrmGetActiveForm();
    RectangleType r;

    if (e->eType == ctlRepeatEvent && opens) {
        opened();
        opens = 0;
        return true;
    }
    if (e->eType < frmLoadEvent || e->eType > frmTitleSelectEvent)
        return false;
    *end++ = '[';
    put(e->eType);
    put(FrmGetActiveFormID());
    *end++ = ']';
    *end = 0;
    switch (e->eType) {
    case frmOpenEvent:
        FrmDrawForm(form);
        focus(form);
        return true;
    case frmUpdateEvent:
        /* Some draw themselves and a mark; the rest leave it to the system. */
        if (!(e->data.frmUpdate.updateCode & 1))
            return false;
        FrmDrawForm(form);
        drawnSo++;
        RctSetRectangle(&r, 20 + drawnSo % 30, 30, 9, 9);
        WinDrawRectangle(&r, 3);
        return true;
    case frmCloseEvent:
        there[(FrmGetActiveFormID() - 2000) / 100] = false;
        return false;
    default:
        return false;
    }
}

static void loop(UInt16 ticks)
{
    UInt32 until = TimGetTicks() + ticks;
    EventType e;
    Err error;
    UInt16 n;

    for (n = 0; n < 200; n++) {
        EvtGetEvent(&e, 3);
        if (e.eType == nilEvent) {
            if (TimGetTicks() >= until)
                break;
            continue;
        }
        /* The system's own, to look at the battery: it comes by the clock. */
        if (e.eType == keyDownEvent && e.data.keyDown.chr > 255 && e.data.keyDown.chr != menuChr)
            continue;
        if (e.eType != penMoveEvent)
            put(e.eType);
        if (e.eType >= ctlEnterEvent && e.eType < frmLoadEvent)
            put(e.data.generic.datum[0]);
        if (e.eType == winEnterEvent || e.eType == winExitEvent) {
            put(whose(e.data.winEnter.enterWindow));
            put(whose(e.data.winEnter.exitWindow));
        } else if (e.eType >= frmLoadEvent && e.eType <= frmCloseEvent) {
            put(e.data.frmLoad.formID);
            if (e.eType == frmUpdateEvent)
                put(e.data.frmUpdate.updateCode);
        }
        if (SysHandleEvent(&e))
            continue;
        if (MenuHandleEvent(0, &e, &error))
            continue;
        if (e.eType == frmLoadEvent) {
            UInt16 id = e.data.frmLoad.formID;
            FormType *form = FrmInitForm(id);

            there[(id - 2000) / 100] = true;
            FrmSetActiveForm(form);
            FrmSetEventHandler(form, handled);
        } else {
            FrmDispatchEvent(&e);
        }
    }
}

static void told(UInt16 step, const Char *what, UInt16 value)
{
    Char name[40];
    Boolean on = InsPtEnabled();

    /* The insertion point's blink is not the matter here. */
    InsPtEnable(false);
    StrPrintF(name, "%d %s %d", step, what, value);
    end = probeNumber(probeResult, FrmGetActiveFormID());
    *end++ = ' ';
    end = probeNumber(end, on);
    *end++ = ' ';
    if (FrmGetActiveForm())
        end = probeNumber(end, (Int16)FrmGetFocus(FrmGetActiveForm()));
    *end++ = ' ';
    StrCopy(end, seen);
    probe("flow", name, probeResult);
    picture(name);
    InsPtEnable(on);
    end = seen;
    *end = 0;
}

/* One of those open, or not, but the active one; none, FORMS. */
static UInt16 another(Boolean open)
{
    UInt16 active = (FrmGetActiveFormID() - 2000) / 100, from = any(FORMS), i;

    for (i = 0; i < FORMS; i++) {
        UInt16 at = (from + i) % FORMS;

        if (there[at] == open && at != active)
            return at;
    }
    return FORMS;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 step, other, value, ticks;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    FrmGotoForm(2000);
    loop(0);
    told(0, "first", 2000);
    for (step = 1; step <= 45; step++) {
        const Char *what = 0;

        value = any(6);
        ticks = 0;
        switch (any(24)) {
        case 0: case 1: case 2:
            what = "goto";
            other = another(false);
            if (other == FORMS)
                break;
            value = 2000 + 100 * other;
            FrmGotoForm(value);
            break;
        case 3: case 4: case 5: case 6:
            what = "popup";
            other = another(false);
            if (other == FORMS)
                break;
            value = 2000 + 100 * other;
            FrmPopupForm(value);
            break;
        case 7: case 8:
            what = "return";
            other = another(true);
            if (other == FORMS)
                break;
            there[(FrmGetActiveFormID() - 2000) / 100] = false;
            value = value < 4 ? 0 : 2000 + 100 * other;
            FrmReturnToForm(value);
            break;
        case 9: case 10:
            what = "update";
            other = another(true);
            if (other == FORMS || value < 3)
                other = (FrmGetActiveFormID() - 2000) / 100;
            FrmUpdateForm(2000 + 100 * other, value);
            break;
        case 11:
            what = "save all";
            FrmSaveAllForms();
            break;
        case 12:
            if (value < 2) {
                what = "close all";
                FrmCloseAllForms();
                for (other = 0; other < FORMS; other++)
                    there[other] = false;
                value = 2000 + 100 * any(FORMS);
                FrmGotoForm(value);
            } else {
                what = "set menu";
                value = value & 1 ? 1000 : 1100;
                FrmSetMenu(FrmGetActiveForm(), value);
            }
            break;
        case 13:
            what = "menu";
            EvtEnqueueKey(menuChr, 0, commandKeyMask);
            loop(0);
            told(step, "menu open", value);
            if (value < 3) {
                ask(8 + any(60), 5 + any(40), 100, 100);
                ticks = 40;
                loop(ticks);
            }
            MenuEraseStatus(0);
            break;
        case 14: case 15: case 16: case 17:
            what = "tap";
            ask(2 + any(156), 2 + any(156), 50, 60 + any(200));
            ticks = 45;
            break;
        case 18: case 19: case 20:
            what = "type";
            type(value + 1);
            break;
        case 21:
            what = "focus";
            if (value < 2)
                FrmSetFocus(FrmGetActiveForm(), noFocus);
            else
                focus(FrmGetActiveForm());
            break;
        case 22: case 23: {
            EventType e;

            what = value & 1 ? "alert" : "dialog";
            opens = value & 1 ? 1 : 2;
            MemSet(&e, sizeof e, 0);
            e.eType = ctlRepeatEvent;
            EvtAddEventToQueue(&e);
            break;
        }
        }
        loop(ticks);
        told(step, what, value);
    }
    FrmCloseAllForms();
    probeEnd();
    return 0;
}
