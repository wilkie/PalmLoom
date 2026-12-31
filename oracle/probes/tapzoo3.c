/*
 * 5 forms of a list, two popup triggers with theirs, a scroll bar, a
 * checkbox, a selector and a menu bar, made in a pseudo-random order, seed
 * 3, and each tapped 9 times: on one of them, anywhere, or, the menu's
 * key given, on the bar and then under it; in a popped up list a second
 * tap. After each the events there were, with their first word, what the
 * list, triggers and bar then have; and the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static UInt16 step, base;
static Char seen[130];

static Char *put(Char *p, Int32 n)
{
    p = probeNumber(p, n);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void *object(UInt16 id)
{
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void ask(Int16 x, Int16 y, UInt16 after, UInt16 hold)
{
    Char args[40], ms[8];

    StrPrintF(args, "tap %d %d after %d", x, y, after);
    probeNumber(ms, hold);
    probe("pen", args, ms);
}

static void events(UInt16 ticks)
{
    UInt32 until = TimGetTicks() + ticks;
    EventType e;
    UInt16 error;
    Char *p = seen;

    *p = 0;
    do {
        EvtGetEvent(&e, 5);
        if (e.eType == nilEvent)
            continue;
        /* The system's own, to look at the battery: it comes by the clock. */
        if (e.eType == keyDownEvent && e.data.keyDown.chr != menuChr)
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

static void told(const Char *what)
{
    Char name[24];
    Char *p = probeResult;
    Int16 value, min, max, page, i;

    for (i = 1; i < 4; i++)
        p = put(p, LstGetSelection(object(base + i)));
    SclGetScrollBar(object(base + 6), &value, &min, &max, &page);
    p = put(p, value);
    p = put(p, CtlGetValue(object(base + 7)));
    StrCopy(p, seen);
    StrPrintF(name, "%d %s", step++, what);
    probe("tapped", name, probeResult);
    picture(name);
}

static void taps(const Char *what, Int16 x, Int16 y, Int16 x2, Int16 y2, UInt16 hold)
{
    EventType e;

    if (what[0] == 'm') {
        MemSet(&e, sizeof e, 0);
        e.eType = keyDownEvent;
        e.data.keyDown.chr = menuChr;
        e.data.keyDown.modifiers = commandKeyMask;
        EvtAddEventToQueue(&e);
    }
    ask(x, y, 100, hold);
    if (x2)
        ask(x2, y2, 900, hold);
    /* And off a list that is still up, its own arrow tapped. */
    if (what[0] == 'p')
        ask(2, 157, 1700, 60);
    events(what[0] == 'p' ? 230 : x2 ? 150 : 60);
    MenuEraseStatus(NULL);
    told(what);
}

static void open(UInt16 id)
{
    base = id;
    form = FrmInitForm(id);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    events(5);
    told("open");
}

static void leave(void)
{
    FrmEraseForm(form);
    FrmDeleteForm(form);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    open(2000);
    taps("list", 23, 57, 0, 0, 100);
    taps("any", 19, 129, 0, 0, 160);
    taps("any", 8, 130, 0, 0, 60);
    taps("list", 28, 40, 0, 0, 60);
    taps("any", 6, 134, 0, 0, 60);
    taps("menu", 19, 5, 52, 62, 100);
    taps("any", 98, 152, 0, 0, 160);
    taps("popup", 88, 29, 140, 107, 160);
    taps("menu", 32, 5, 42, 69, 160);
    leave();
    open(2100);
    taps("popup", 87, 48, 80, 156, 100);
    taps("any", 26, 135, 0, 0, 100);
    taps("menu", 55, 5, 76, 66, 100);
    taps("list", 13, 36, 0, 0, 100);
    taps("list", 43, 56, 0, 0, 100);
    taps("menu", 93, 5, 32, 18, 160);
    taps("any", 132, 73, 0, 0, 160);
    taps("menu", 10, 5, 79, 50, 60);
    taps("popup", 91, 27, 64, 53, 60);
    leave();
    open(2200);
    taps("list", 16, 63, 0, 0, 100);
    taps("menu", 7, 5, 83, 69, 160);
    taps("list", 22, 56, 0, 0, 100);
    taps("menu", 55, 5, 62, 16, 100);
    taps("bar", 154, 89, 0, 0, 60);
    taps("popup", 86, 23, 90, 39, 100);
    taps("popup", 90, 54, 82, 53, 60);
    taps("any", 33, 133, 0, 0, 60);
    taps("popup", 86, 23, 109, 38, 160);
    leave();
    open(2300);
    taps("popup", 86, 24, 128, 141, 100);
    taps("any", 47, 34, 0, 0, 160);
    taps("any", 13, 131, 0, 0, 60);
    taps("menu", 36, 5, 103, 51, 60);
    taps("menu", 39, 5, 78, 48, 160);
    taps("bar", 146, 106, 0, 0, 100);
    taps("any", 51, 44, 0, 0, 100);
    taps("menu", 22, 5, 65, 32, 60);
    taps("menu", 32, 5, 93, 40, 160);
    leave();
    open(2400);
    taps("menu", 27, 5, 38, 48, 100);
    taps("menu", 36, 5, 9, 75, 60);
    taps("any", 36, 127, 0, 0, 60);
    taps("menu", 116, 5, 73, 22, 100);
    taps("menu", 30, 5, 23, 48, 100);
    taps("popup", 86, 28, 87, 93, 160);
    taps("popup", 86, 28, 97, 93, 60);
    taps("menu", 102, 5, 108, 30, 160);
    taps("popup", 91, 49, 81, 91, 100);
    leave();

    probeEnd();
    return 0;
}
