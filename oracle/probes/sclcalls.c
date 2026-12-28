/*
 * A scroll bar drawn and given events by the program itself:
 * SclDrawScrollBar of one with nothing to scroll and of one with, before
 * and after the form is drawn, over a black patch, its attributes after
 * each; SclSetScrollBar over the same patch; then SclHandleEvent of the
 * pen's events, of the bar's own and of another's, of a key, and of a bar
 * with nothing to scroll.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"
#include "picture.h"

static ScrollBarType *bar(UInt16 id)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void state(const Char *name, UInt16 id)
{
    picture(name);
    probeHex(probeResult, (const UInt8 *)bar(id) + 10, 2);
    probe("attributes", name, probeResult);
}

static void patch(void)
{
    RectangleType r;

    RctSetRectangle(&r, 10, 50, 150, 20);
    WinDrawRectangle(&r, 0);
}

static void draw(const Char *name, UInt16 id)
{
    patch();
    SclDrawScrollBar(bar(id));
    state(name, id);
}

/* Takes events for the bar of that id until it has said its last. */
static void events(const Char *name, UInt16 id)
{
    EventType e;
    Char args[48];
    Char *p;
    Int16 n = 0, quiet = 0, i, repeats = 0;
    Int16 x, y;
    Boolean down, handled;

    for (i = 0; i < 400 && quiet < 20; i++) {
        EvtGetEvent(&e, 2);
        EvtGetPen(&x, &y, &down);
        if (e.eType == nilEvent) {
            if (!down)
                quiet++;
            continue;
        }
        quiet = 0;
        handled = SclHandleEvent(bar(id), &e);
        if (e.eType == penMoveEvent)
            continue;
        if (e.eType == sclRepeatEvent && repeats++ > 0)
            continue;
        StrCopy(args, name);
        p = args + StrLen(args);
        *p++ = ' ';
        probeNumber(p, n++);
        p = probeNumber(probeResult, e.eType);
        *p++ = ' ';
        probeNumber(p, handled);
        probe("event", args, probeResult);
    }
    number("repeats", name, repeats);
}

static void press(const Char *name, const Char *stroke, Int16 ms, UInt16 id)
{
    Int16 value, min, max, page;

    probeNote(name);
    probeNumber(probeResult, ms);
    probe("pen", stroke, probeResult);
    events(name, id);
    state(name, id);
    SclGetScrollBar(bar(id), &value, &min, &max, &page);
    number("value", name, value);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    EventType e;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("before");
    form = FrmInitForm(1900);
    FrmSetActiveForm(form);
    draw("before, nothing to scroll", 1901);
    draw("again, nothing to scroll", 1901);
    draw("before, something", 1902);

    probeNote("drawn");
    FrmDrawForm(form);
    state("form", 1901);
    draw("nothing to scroll", 1901);
    patch();
    SclSetScrollBar(bar(1901), 0, 0, 0, 10);
    state("set as it was", 1901);
    patch();
    SclSetScrollBar(bar(1901), 3, 3, 3, 10);
    state("set, still nothing", 1901);
    patch();
    SclSetScrollBar(bar(1901), 0, 0, 100, 10);
    state("set, something", 1901);
    draw("something", 1901);
    patch();
    SclSetScrollBar(bar(1901), 0, 0, 100, 10);
    state("set the same", 1901);
    patch();
    SclSetScrollBar(bar(1902), 0, 0, 0, 10);
    state("set to nothing", 1902);
    patch();
    SclSetScrollBar(bar(1902), 0, 0, 0, 10);
    state("set to nothing again", 1902);

    probeNote("handled");
    SclSetScrollBar(bar(1902), 5, 0, 20, 4);
    MemSet(&e, sizeof e, 0);
    e.eType = keyDownEvent;
    number("handled", "a key", SclHandleEvent(bar(1901), &e));
    e.eType = sclEnterEvent;
    e.data.sclEnter.scrollBarID = 1902;
    e.data.sclEnter.pScrollBar = bar(1902);
    number("handled", "another's enter", SclHandleEvent(bar(1901), &e));
    e.eType = sclExitEvent;
    e.data.sclEnter.scrollBarID = 1901;
    e.data.sclEnter.pScrollBar = bar(1901);
    number("handled", "its exit", SclHandleEvent(bar(1901), &e));
    press("arrow", "stroke 156,135 156,135 after 100", 100, 1901);
    press("page", "stroke 156,100 156,100 after 100", 100, 1901);
    press("held", "stroke 156,135 156,135 after 100", 600, 1901);
    press("beside", "stroke 100,135 100,135 after 100", 100, 1901);
    SclSetScrollBar(bar(1901), 0, 0, 0, 10);
    press("nothing", "stroke 156,135 156,135 after 100", 100, 1901);
    probeEnd();
    return 0;
}
