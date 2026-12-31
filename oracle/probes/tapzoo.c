/*
 * 5 forms of a list, two popup triggers with theirs, a scroll bar, a
 * checkbox, a selector and a menu bar, made in a pseudo-random order, seed
 * 1, and each tapped 7 times: on one of them, anywhere, or, the menu's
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
    taps("list", 4, 27, 0, 0, 100);
    taps("menu", 23, 5, 25, 78, 160);
    taps("bar", 152, 84, 0, 0, 60);
    taps("bar", 150, 94, 0, 0, 100);
    taps("menu", 36, 5, 88, 84, 100);
    taps("list", 52, 41, 0, 0, 100);
    taps("popup", 90, 50, 110, 117, 160);
    leave();
    open(2100);
    taps("menu", 6, 5, 96, 34, 60);
    taps("any", 129, 109, 0, 0, 160);
    taps("bar", 154, 100, 0, 0, 100);
    taps("bar", 146, 97, 0, 0, 100);
    taps("menu", 56, 5, 11, 52, 160);
    taps("popup", 91, 51, 122, 102, 60);
    taps("any", 8, 124, 0, 0, 60);
    leave();
    open(2200);
    taps("list", 32, 26, 0, 0, 60);
    taps("list", 21, 41, 0, 0, 60);
    taps("menu", 16, 5, 61, 35, 60);
    taps("bar", 151, 78, 0, 0, 60);
    taps("menu", 71, 5, 108, 51, 100);
    taps("any", 34, 125, 0, 0, 160);
    taps("popup", 88, 27, 104, 73, 60);
    leave();
    open(2300);
    taps("list", 27, 39, 0, 0, 100);
    taps("any", 25, 128, 0, 0, 60);
    taps("menu", 34, 5, 89, 36, 60);
    taps("popup", 88, 47, 71, 53, 60);
    taps("any", 36, 129, 0, 0, 60);
    taps("any", 17, 122, 0, 0, 60);
    taps("list", 44, 45, 0, 0, 100);
    leave();
    open(2400);
    taps("menu", 61, 5, 80, 24, 60);
    taps("popup", 87, 24, 124, 108, 160);
    taps("menu", 21, 5, 36, 68, 60);
    taps("bar", 151, 120, 0, 0, 100);
    taps("list", 27, 68, 0, 0, 100);
    taps("menu", 67, 5, 25, 83, 100);
    taps("list", 7, 39, 0, 0, 160);
    leave();

    probeEnd();
    return 0;
}
