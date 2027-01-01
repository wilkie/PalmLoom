/*
 * Taps and scroll buttons made in a pseudo-random order, seed 1, while the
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

    ask(116, 70, 60, 160);
    ask(61, 41, 320, 60);
    ask(99, 57, 760, 100);
    press("up", 1200);
    ask(3, 155, 2700, 100);
    ask(3, 155, 3400, 100);
    popup(0, 180, 410);
    ask(108, 69, 60, 100);
    ask(27, 49, 320, 160);
    ask(106, 72, 760, 100);
    ask(78, 77, 1200, 100);
    ask(124, 64, 1640, 160);
    ask(3, 155, 3140, 100);
    ask(3, 155, 3840, 100);
    popup(1, 224, 454);
    ask(97, 24, 60, 100);
    ask(135, 102, 500, 100);
    ask(150, 156, 2440, 100);
    formed(2, 154, 314);
    press("down", 60);
    ask(8, 152, 400, 60);
    ask(82, 145, 840, 160);
    ask(130, 151, 1180, 60);
    ask(20, 146, 3120, 100);
    ask(20, 146, 3820, 100);
    alert(3, 222, 452);
    ask(9, 149, 60, 100);
    ask(107, 126, 500, 100);
    ask(150, 156, 2000, 100);
    formed(4, 110, 270);
    ask(86, 119, 60, 160);
    ask(129, 142, 320, 60);
    ask(67, 10, 760, 160);
    press("up", 1020);
    ask(73, 65, 1360, 100);
    ask(20, 146, 3220, 100);
    ask(20, 146, 3920, 100);
    alert(5, 232, 462);
    ask(139, 76, 60, 160);
    ask(39, 105, 400, 60);
    ask(24, 75, 660, 100);
    ask(20, 146, 2700, 100);
    ask(20, 146, 3400, 100);
    dialog(6, 180, 410);
    ask(59, 6, 60, 100);
    press("up", 320);
    ask(42, 143, 660, 160);
    ask(20, 68, 1100, 160);
    ask(88, 77, 1440, 60);
    ask(20, 146, 2740, 100);
    ask(20, 146, 3440, 100);
    dialog(7, 184, 414);
    ask(34, 149, 60, 100);
    press("up", 320);
    ask(121, 142, 660, 160);
    ask(20, 146, 2700, 100);
    ask(20, 146, 3400, 100);
    alert(8, 180, 410);
    ask(119, 149, 60, 60);
    press("down", 400);
    ask(89, 153, 740, 100);
    press("up", 1080);
    ask(20, 146, 2580, 100);
    ask(20, 146, 3280, 100);
    alert(9, 168, 398);
    ask(63, 72, 60, 160);
    ask(138, 126, 400, 160);
    ask(150, 156, 1620, 100);
    formed(10, 72, 232);
    press("up", 60);
    ask(150, 156, 1360, 100);
    formed(11, 46, 206);
    ask(117, 23, 60, 100);
    ask(156, 127, 320, 60);
    ask(150, 156, 2360, 100);
    formed(12, 146, 306);
    press("up", 60);
    ask(39, 34, 400, 100);
    ask(98, 21, 660, 160);
    ask(20, 146, 2060, 100);
    ask(20, 146, 2760, 100);
    alert(13, 116, 346);
    ask(138, 19, 60, 100);
    ask(150, 156, 1360, 100);
    formed(14, 46, 206);
    press("up", 60);
    press("up", 400);
    ask(50, 63, 740, 160);
    ask(20, 146, 2040, 100);
    ask(20, 146, 2740, 100);
    alert(15, 114, 344);
    ask(98, 146, 60, 100);
    ask(80, 145, 500, 60);
    ask(26, 151, 760, 160);
    ask(12, 145, 1100, 160);
    ask(20, 146, 2400, 100);
    ask(20, 146, 3100, 100);
    alert(16, 150, 380);

    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
