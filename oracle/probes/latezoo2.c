/*
 * Taps and scroll buttons made in a pseudo-random order, seed 2, while the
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

    ask(132, 97, 60, 160);
    ask(9, 95, 400, 100);
    ask(95, 51, 740, 60);
    press("down", 1000);
    ask(3, 155, 2300, 100);
    ask(3, 155, 3000, 100);
    popup(0, 140, 370);
    ask(145, 48, 60, 100);
    ask(95, 153, 400, 100);
    ask(43, 104, 740, 160);
    ask(69, 147, 1180, 160);
    ask(81, 145, 1620, 160);
    ask(20, 146, 3660, 100);
    ask(20, 146, 4360, 100);
    dialog(1, 276, 506);
    ask(50, 92, 60, 60);
    ask(81, 79, 500, 160);
    ask(25, 153, 940, 60);
    ask(21, 89, 1280, 160);
    ask(150, 156, 2500, 100);
    formed(2, 160, 320);
    press("up", 60);
    ask(150, 156, 1560, 100);
    formed(3, 66, 226);
    ask(135, 36, 60, 100);
    ask(17, 110, 320, 160);
    ask(150, 156, 1540, 100);
    formed(4, 64, 224);
    ask(42, 75, 60, 60);
    ask(88, 63, 320, 160);
    ask(33, 77, 580, 60);
    ask(20, 146, 1800, 100);
    ask(20, 146, 2500, 100);
    dialog(5, 90, 320);
    ask(115, 73, 60, 60);
    ask(13, 69, 400, 100);
    ask(13, 68, 840, 160);
    ask(115, 83, 1180, 100);
    ask(24, 114, 1520, 160);
    ask(20, 146, 3460, 100);
    ask(20, 146, 4160, 100);
    dialog(6, 256, 486);
    ask(52, 142, 60, 60);
    press("up", 320);
    ask(10, 65, 660, 60);
    ask(106, 149, 1100, 160);
    ask(83, 152, 1540, 60);
    ask(20, 146, 2760, 100);
    ask(20, 146, 3460, 100);
    alert(7, 186, 416);
    ask(75, 46, 60, 60);
    ask(61, 73, 320, 160);
    ask(73, 83, 660, 60);
    ask(97, 77, 1100, 60);
    ask(3, 155, 3040, 100);
    ask(3, 155, 3740, 100);
    popup(8, 214, 444);
    ask(73, 142, 60, 160);
    ask(25, 66, 320, 160);
    ask(150, 156, 1620, 100);
    formed(9, 72, 232);
    ask(6, 117, 60, 60);
    ask(131, 141, 400, 60);
    press("down", 740);
    ask(20, 146, 2680, 100);
    ask(20, 146, 3380, 100);
    alert(10, 178, 408);
    ask(115, 146, 60, 160);
    press("down", 400);
    ask(20, 146, 1900, 100);
    ask(20, 146, 2600, 100);
    alert(11, 100, 330);
    press("up", 60);
    ask(63, 151, 400, 60);
    ask(39, 144, 660, 100);
    ask(20, 146, 1960, 100);
    ask(20, 146, 2660, 100);
    alert(12, 106, 336);
    ask(109, 127, 60, 160);
    ask(126, 80, 400, 160);
    ask(41, 79, 840, 60);
    ask(20, 146, 2240, 100);
    ask(20, 146, 2940, 100);
    dialog(13, 134, 364);
    ask(11, 34, 60, 100);
    ask(3, 155, 1360, 100);
    ask(3, 155, 2060, 100);
    popup(14, 46, 276);
    ask(41, 42, 60, 100);
    ask(91, 52, 320, 100);
    ask(93, 148, 760, 160);
    ask(150, 156, 2180, 100);
    formed(15, 128, 288);
    ask(85, 72, 60, 60);
    ask(3, 155, 1560, 100);
    ask(3, 155, 2260, 100);
    popup(16, 66, 296);

    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
