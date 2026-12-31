/*
 * 5 forms of a list, two popup triggers with theirs, a scroll bar, a
 * checkbox, a selector and a menu bar, made in a pseudo-random order, seed
 * 2, and each tapped 9 times: on one of them, anywhere, or, the menu's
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
    taps("menu", 30, 5, 24, 65, 100);
    taps("any", 135, 63, 0, 0, 160);
    taps("any", 127, 128, 0, 0, 100);
    taps("menu", 31, 5, 63, 58, 160);
    taps("any", 56, 83, 0, 0, 100);
    taps("popup", 90, 49, 76, 69, 160);
    taps("any", 36, 137, 0, 0, 100);
    taps("menu", 15, 5, 66, 79, 100);
    taps("menu", 6, 5, 104, 57, 160);
    leave();
    open(2100);
    taps("bar", 151, 112, 0, 0, 60);
    taps("popup", 88, 27, 113, 34, 60);
    taps("menu", 34, 5, 45, 32, 100);
    taps("menu", 18, 5, 81, 67, 100);
    taps("list", 20, 20, 0, 0, 160);
    taps("list", 4, 20, 0, 0, 100);
    taps("popup", 86, 52, 83, 104, 60);
    taps("bar", 151, 76, 0, 0, 100);
    taps("bar", 151, 128, 0, 0, 60);
    leave();
    open(2200);
    taps("menu", 3, 5, 91, 66, 100);
    taps("popup", 90, 24, 78, 29, 60);
    taps("list", 7, 37, 0, 0, 100);
    taps("any", 53, 150, 0, 0, 100);
    taps("popup", 90, 24, 77, 23, 60);
    taps("menu", 6, 5, 32, 76, 100);
    taps("bar", 151, 97, 0, 0, 60);
    taps("any", 88, 101, 0, 0, 60);
    taps("popup", 90, 24, 66, 26, 100);
    leave();
    open(2300);
    taps("any", 60, 103, 0, 0, 160);
    taps("menu", 11, 5, 63, 70, 160);
    taps("list", 53, 34, 0, 0, 160);
    taps("menu", 5, 5, 65, 49, 160);
    taps("menu", 28, 5, 94, 74, 100);
    taps("menu", 23, 5, 95, 24, 160);
    taps("bar", 149, 97, 0, 0, 100);
    taps("menu", 2, 5, 44, 73, 160);
    taps("any", 45, 24, 0, 0, 160);
    leave();
    open(2400);
    taps("any", 78, 127, 0, 0, 60);
    taps("popup", 90, 52, 95, 65, 100);
    taps("any", 23, 131, 0, 0, 100);
    taps("any", 29, 134, 0, 0, 160);
    taps("popup", 89, 26, 102, 44, 160);
    taps("popup", 90, 52, 68, 80, 160);
    taps("list", 36, 62, 0, 0, 60);
    taps("bar", 148, 75, 0, 0, 100);
    taps("popup", 89, 26, 124, 42, 60);
    leave();

    probeEnd();
    return 0;
}
