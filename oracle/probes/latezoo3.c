/*
 * Taps and scroll buttons made in a pseudo-random order, seed 3, while the
 * program sleeps, 17 times; then an alert, a dialog, a popup list or the
 * form's own events, which come to them late, and a tap or two in time that
 * end it. After each what was answered, the events there were after with
 * their first word, what the objects then have, and the screen by hash
 * (picture.h).
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static Char seen[130];

static Char *put(Char *p, Int32 n)
{
    p = probeNumber(p, n);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void *object(FormType *in, UInt16 id)
{
    return FrmGetObjectPtr(in, FrmGetObjectIndex(in, id));
}

static void ask(Int16 x, Int16 y, UInt16 after, UInt16 hold)
{
    Char args[40], ms[8];

    StrPrintF(args, "tap %d %d after %d", x, y, after);
    probeNumber(ms, hold);
    probe("pen", args, ms);
}

static __attribute__((unused)) void press(const Char *which, UInt16 after)
{
    Char args[40];

    StrPrintF(args, "press %s after %d", which, after);
    probe("button", args, "100");
}

static void events(UInt32 until)
{
    EventType e;
    UInt16 error;
    Char *p = seen;

    *p = 0;
    do {
        EvtGetEvent(&e, 5);
        if (e.eType == nilEvent)
            continue;
        /* The system's own, to look at the battery: it comes by the clock. */
        if (e.eType == keyDownEvent && e.data.keyDown.chr != pageUpChr && e.data.keyDown.chr != pageDownChr)
            continue;
        if (p < seen + 110 && e.eType != penMoveEvent) {
            p = put(p, e.eType);
            if (e.eType >= ctlEnterEvent)
                p = put(p, e.data.generic.datum[0]);
        }
        if (!MenuHandleEvent(NULL, &e, &error))
            FrmHandleEvent(form, &e);
    } while (e.eType != nilEvent || TimGetTicks() < until);
}

static Char *has(Char *p, FormType *in, UInt16 base)
{
    UInt16 i;

    for (i = 1; i < 4; i++)
        p = put(p, CtlGetValue(object(in, base + i)));
    p = put(p, LstGetSelection(object(in, base + 6)));
    p = put(p, FrmGetFocus(in));
    return put(p, FldGetInsPtPosition(object(in, base + 5)));
}

static void told(const Char *what, UInt16 n, Char *p, UInt32 until)
{
    Char name[24];

    events(until);
    /* The insertion point's blink is not the matter here. */
    FrmSetFocus(form, noFocus);
    StrCopy(has(p, form, 2000), seen);
    StrPrintF(name, "%d %s", n, what);
    probe("late", name, probeResult);
    picture(name);
}

static __attribute__((unused)) void alert(UInt16 n, UInt16 busy, UInt16 end)
{
    UInt32 until = TimGetTicks() + end;

    SysTaskDelay(busy);
    told("alert", n, put(probeResult, FrmAlert(1000)), until);
}

static __attribute__((unused)) void dialog(UInt16 n, UInt16 busy, UInt16 end)
{
    UInt32 until = TimGetTicks() + end;
    FormType *over = FrmInitForm(2100);
    Char *p;

    FldInsert(object(over, 2105), "Some text", 9);
    SysTaskDelay(busy);
    p = put(probeResult, FrmDoDialog(over));
    p = has(p, over, 2100);
    FrmDeleteForm(over);
    told("dialog", n, p, until);
}

static __attribute__((unused)) void popup(UInt16 n, UInt16 busy, UInt16 end)
{
    UInt32 until = TimGetTicks() + end;

    SysTaskDelay(busy);
    told("popup", n, put(probeResult, LstPopupList(object(form, 2010))), until);
}

static __attribute__((unused)) void formed(UInt16 n, UInt16 busy, UInt16 end)
{
    UInt32 until = TimGetTicks() + end;

    SysTaskDelay(busy);
    told("form", n, probeResult, until);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FldInsert(object(form, 2005), "Words in it", 11);

    ask(94, 76, 60, 60);
    ask(42, 75, 500, 60);
    ask(70, 123, 840, 160);
    ask(31, 153, 1280, 160);
    ask(12, 51, 1620, 60);
    ask(150, 156, 2920, 100);
    formed(0, 202, 362);
    ask(109, 131, 60, 100);
    ask(29, 100, 500, 60);
    ask(102, 114, 840, 160);
    press("up", 1280);
    ask(20, 146, 3220, 100);
    ask(20, 146, 3920, 100);
    dialog(1, 232, 462);
    ask(55, 147, 60, 60);
    ask(32, 143, 400, 60);
    ask(41, 78, 840, 100);
    ask(150, 156, 2240, 100);
    formed(2, 134, 294);
    press("up", 60);
    ask(34, 144, 400, 160);
    ask(70, 145, 740, 60);
    ask(20, 146, 2240, 100);
    ask(20, 146, 2940, 100);
    alert(3, 134, 364);
    ask(145, 28, 60, 160);
    ask(79, 67, 500, 100);
    ask(97, 60, 940, 60);
    ask(100, 80, 1280, 100);
    ask(157, 73, 1620, 160);
    ask(3, 155, 2920, 100);
    ask(3, 155, 3620, 100);
    popup(4, 202, 432);
    ask(22, 70, 60, 100);
    ask(150, 156, 2000, 100);
    formed(5, 110, 270);
    ask(44, 58, 60, 100);
    press("up", 400);
    ask(99, 74, 740, 60);
    ask(150, 156, 2340, 100);
    formed(6, 144, 304);
    ask(42, 115, 60, 100);
    ask(87, 111, 400, 160);
    ask(100, 93, 840, 60);
    ask(20, 146, 2240, 100);
    ask(20, 146, 2940, 100);
    dialog(7, 134, 364);
    ask(64, 115, 60, 100);
    press("down", 500);
    ask(120, 90, 840, 160);
    ask(37, 112, 1180, 60);
    press("down", 1440);
    ask(20, 146, 3380, 100);
    ask(20, 146, 4080, 100);
    dialog(8, 248, 478);
    press("down", 60);
    ask(139, 23, 400, 60);
    ask(150, 156, 2260, 100);
    formed(9, 136, 296);
    ask(35, 99, 60, 60);
    ask(20, 146, 1480, 100);
    ask(20, 146, 2180, 100);
    dialog(10, 58, 288);
    ask(22, 74, 60, 100);
    ask(150, 156, 1920, 100);
    formed(11, 102, 262);
    press("down", 60);
    ask(20, 141, 400, 160);
    ask(34, 3, 660, 100);
    ask(20, 146, 2700, 100);
    ask(20, 146, 3400, 100);
    alert(12, 180, 410);
    ask(63, 70, 60, 100);
    ask(3, 155, 1280, 100);
    ask(3, 155, 1980, 100);
    popup(13, 38, 268);
    press("up", 60);
    ask(20, 146, 1560, 100);
    ask(20, 146, 2260, 100);
    dialog(14, 66, 296);
    ask(28, 141, 60, 100);
    ask(20, 146, 2000, 100);
    ask(20, 146, 2700, 100);
    alert(15, 110, 340);
    ask(87, 47, 60, 60);
    press("down", 500);
    ask(83, 69, 840, 160);
    ask(99, 67, 1280, 60);
    ask(82, 109, 1620, 160);
    ask(3, 155, 3120, 100);
    ask(3, 155, 3820, 100);
    popup(16, 222, 452);

    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
