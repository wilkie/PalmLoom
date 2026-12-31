/*
 * 5 forms of a list, two popup triggers with theirs, a scroll bar, a
 * checkbox, a selector and a menu bar, made in a pseudo-random order, seed
 * 4, and each tapped 9 times: on one of them, anywhere, or, the menu's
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
    taps("any", 87, 37, 0, 0, 160);
    taps("bar", 149, 84, 0, 0, 60);
    taps("any", 47, 91, 0, 0, 100);
    taps("menu", 43, 5, 85, 85, 160);
    taps("bar", 146, 75, 0, 0, 100);
    taps("bar", 152, 87, 0, 0, 100);
    taps("popup", 88, 27, 83, 121, 100);
    taps("any", 10, 91, 0, 0, 60);
    taps("popup", 88, 27, 119, 146, 100);
    leave();
    open(2100);
    taps("popup", 88, 51, 77, 98, 100);
    taps("any", 80, 107, 0, 0, 160);
    taps("bar", 152, 115, 0, 0, 100);
    taps("any", 29, 130, 0, 0, 100);
    taps("popup", 89, 29, 107, 56, 100);
    taps("bar", 149, 111, 0, 0, 60);
    taps("popup", 88, 51, 101, 78, 100);
    taps("popup", 88, 51, 99, 91, 160);
    taps("any", 103, 99, 0, 0, 160);
    leave();
    open(2200);
    taps("menu", 24, 5, 94, 33, 60);
    taps("menu", 45, 5, 37, 83, 100);
    taps("list", 11, 20, 0, 0, 160);
    taps("any", 38, 123, 0, 0, 60);
    taps("any", 153, 123, 0, 0, 160);
    taps("popup", 88, 28, 93, 45, 160);
    taps("any", 18, 124, 0, 0, 100);
    taps("list", 7, 59, 0, 0, 160);
    taps("menu", 61, 5, 104, 86, 160);
    leave();
    open(2300);
    taps("any", 7, 123, 0, 0, 60);
    taps("menu", 89, 5, 83, 84, 160);
    taps("any", 37, 124, 0, 0, 60);
    taps("popup", 90, 47, 82, 77, 60);
    taps("menu", 17, 5, 38, 21, 60);
    taps("any", 15, 132, 0, 0, 160);
    taps("popup", 90, 47, 109, 83, 160);
    taps("popup", 89, 29, 124, 94, 160);
    taps("list", 37, 29, 0, 0, 160);
    leave();
    open(2400);
    taps("popup", 91, 47, 113, 83, 60);
    taps("menu", 101, 5, 84, 65, 100);
    taps("list", 30, 51, 0, 0, 60);
    taps("popup", 89, 28, 142, 39, 160);
    taps("any", 31, 136, 0, 0, 60);
    taps("popup", 91, 47, 69, 91, 60);
    taps("menu", 86, 5, 100, 66, 100);
    taps("menu", 55, 5, 36, 49, 100);
    taps("popup", 89, 28, 128, 36, 60);
    leave();

    probeEnd();
    return 0;
}
