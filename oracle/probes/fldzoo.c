/*
 * 7 forms of four fields each, their attributes, font, size and length
 * made in a pseudo-random order, seed 1: each
 * given a text, and then 9 changes: the focus, keys, text put in and
 * taken out, a selection, the insertion point placed, scrolled, not usable
 * or usable, other bounds, a tap. After each the field's length, insertion
 * point, selection, scroll values and height; and the screen by hash
 * (picture.h).
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static UInt16 step;

static const Char *const words[] = {"One", "gypsy jazz", "A longer text than fits in one line of it",
    "", "Two\nlines\nor three"};

static Char *put(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void events(void)
{
    EventType e;

    do {
        EvtGetEvent(&e, 3);
        if (e.eType != nilEvent)
            FrmHandleEvent(form, &e);
    } while (e.eType != nilEvent);
}

static void state(const Char *what, UInt16 id, Int16 answer)
{
    UInt16 index = FrmGetObjectIndex(form, id);
    FieldType *f = FrmGetObjectPtr(form, index);
    RectangleType r;
    UInt16 a, b;
    Int16 x, y;
    Boolean on = InsPtEnabled();
    Char *p;
    Char name[24];

    FldGetBounds(f, &r);
    p = put(probeResult, r.extent.x);
    p = put(p, r.extent.y);
    p = put(p, FldGetTextLength(f));
    p = put(p, FldGetInsPtPosition(f));
    FldGetSelection(f, &a, &b);
    p = put(p, a);
    p = put(p, b);
    p = put(p, FldGetScrollPosition(f));
    p = put(p, FldGetTextHeight(f));
    p = put(p, FldDirty(f));
    p = put(p, on);
    if (on) {
        InsPtGetLocation(&x, &y);
        p = put(p, x);
        p = put(p, y);
    }
    p = put(p, answer);
    StrPrintF(name, "%d %s %d", step++, what, id);
    probe("field", name, probeResult);
    InsPtEnable(false);
    picture(name);
    InsPtEnable(on);
}

static void change(UInt16 id, const Char *what, Int16 arg)
{
    UInt16 index = FrmGetObjectIndex(form, id), length;
    FieldType *f = FrmGetObjectPtr(form, index);
    RectangleType r;
    EventType e;
    Int16 answer = 0;

    length = FldGetTextLength(f);
    switch (what[0]) {
    case 't':
        if (what[1] == 'a') {
            Char args[24];

            FldGetBounds(f, &r);
            StrPrintF(args, "tap %d %d", r.topLeft.x + 4 + arg * 7, r.topLeft.y + 5);
            probe("pen", args, "50");
            SysTaskDelay(12);
        } else {
            FldDelete(f, 0, length);
            answer = FldInsert(f, words[arg], StrLen(words[arg]));
        }
        break;
    case 'f':
        FrmSetFocus(form, index);
        break;
    case 'k':
        MemSet(&e, sizeof e, 0);
        e.eType = keyDownEvent;
        e.data.keyDown.chr = arg;
        FrmSetFocus(form, index);
        answer = FldHandleEvent(f, &e);
        break;
    case 'i':
        answer = FldInsert(f, words[arg], StrLen(words[arg]));
        break;
    case 'd':
        if (what[1] == 'e')
            FldDelete(f, arg < length ? arg : length, arg + 3 < length ? arg + 3 : length);
        else {
            answer = FldScrollable(f, winDown);
            if (answer)
                FldScrollField(f, 1, winDown);
        }
        break;
    case 's':
        if (what[1] == 'e')
            FldSetSelection(f, arg < length ? arg : length, length);
        else
            FldSetScrollPosition(f, arg * 5 < length ? arg * 5 : length);
        break;
    case 'p':
        FldSetInsPtPosition(f, arg * 3 < length ? arg * 3 : length);
        break;
    case 'u':
        if (what[1] == 'p') {
            answer = FldScrollable(f, winUp);
            if (answer)
                FldScrollField(f, 1, winUp);
        } else
            FldSetUsable(f, arg & 1);
        break;
    case 'b':
        FldGetBounds(f, &r);
        r.extent.x = arg / 100;
        r.extent.y = arg % 100;
        FldSetBounds(f, &r);
        break;
    }
    events();
    state(what, id, answer);
}

static void open(UInt16 id)
{
    form = FrmInitForm(id);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
}

static void leave(void)
{
    FrmSetFocus(form, noFocus);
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
    change(2001, "text", 1);
    change(2002, "text", 2);
    change(2003, "text", 2);
    change(2004, "text", 4);
    change(2004, "tap", 0);
    change(2003, "select", 1);
    change(2001, "down", 4);
    change(2001, "insert", 3);
    change(2004, "tap", 4);
    change(2002, "insert", 0);
    change(2003, "select", 4);
    change(2001, "text", 4);
    change(2002, "usable", 4);
    leave();
    open(2100);
    change(2101, "text", 3);
    change(2102, "text", 0);
    change(2103, "text", 1);
    change(2104, "text", 0);
    change(2104, "usable", 1);
    change(2104, "tap", 1);
    change(2103, "select", 3);
    change(2102, "bounds", 6724);
    change(2103, "key", 32);
    change(2101, "insert", 1);
    change(2102, "key", 29);
    change(2101, "tap", 2);
    change(2102, "delete", 4);
    leave();
    open(2200);
    change(2201, "text", 2);
    change(2202, "text", 0);
    change(2203, "text", 4);
    change(2204, "text", 4);
    change(2201, "usable", 1);
    change(2201, "place", 4);
    change(2201, "text", 2);
    change(2202, "focus", 0);
    change(2204, "select", 0);
    change(2204, "insert", 0);
    change(2204, "usable", 2);
    change(2201, "up", 2);
    change(2203, "focus", 4);
    leave();
    open(2300);
    change(2301, "text", 0);
    change(2302, "text", 4);
    change(2303, "text", 2);
    change(2304, "text", 0);
    change(2302, "tap", 1);
    change(2303, "up", 4);
    change(2303, "insert", 0);
    change(2302, "delete", 4);
    change(2304, "key", 45);
    change(2304, "bounds", 3636);
    change(2304, "focus", 2);
    change(2301, "focus", 0);
    change(2302, "down", 1);
    leave();
    open(2400);
    change(2401, "text", 2);
    change(2402, "text", 3);
    change(2403, "text", 4);
    change(2404, "text", 1);
    change(2403, "key", 28);
    change(2404, "key", 55);
    change(2402, "select", 3);
    change(2402, "up", 3);
    change(2401, "key", 8);
    change(2401, "scroll", 4);
    change(2401, "delete", 0);
    change(2402, "select", 2);
    change(2404, "delete", 2);
    leave();
    open(2500);
    change(2501, "text", 3);
    change(2502, "text", 3);
    change(2503, "text", 2);
    change(2504, "text", 4);
    change(2501, "key", 8);
    change(2503, "bounds", 2936);
    change(2503, "insert", 0);
    change(2502, "place", 2);
    change(2501, "text", 3);
    change(2504, "place", 4);
    change(2501, "key", 10);
    change(2504, "insert", 0);
    change(2502, "place", 4);
    leave();
    open(2600);
    change(2601, "text", 0);
    change(2602, "text", 1);
    change(2603, "text", 3);
    change(2604, "text", 2);
    change(2601, "tap", 0);
    change(2604, "delete", 4);
    change(2602, "up", 4);
    change(2604, "key", 46);
    change(2604, "usable", 2);
    change(2603, "usable", 2);
    change(2601, "tap", 0);
    change(2603, "focus", 3);
    change(2601, "delete", 1);
    leave();

    probeEnd();
    return 0;
}
