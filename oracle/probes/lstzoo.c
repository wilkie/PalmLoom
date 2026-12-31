/*
 * 8 forms of four lists each, their items, font, width, rows and state
 * made in a pseudo-random order, seed 1: each
 * drawn, and then given 8 changes: a selection or none, an item made
 * visible, a top item, a height, other choices, scrolled, moved, erased,
 * drawn, hidden, shown. After each the list's bounds, selection, items,
 * rows and what LstScrollList answers; and the screen by hash (picture.h).
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_LISTS
#include "probe.h"
#include "picture.h"

static FormType *form;
static UInt16 step;

static Char *const others[] = {"Red", "Orange", "Yellow", "Green", "Blue", "Indigo", "Violet", "Black", "White"};

static Char *field(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void state(const Char *what, UInt16 id, Int16 answer)
{
    UInt16 index = FrmGetObjectIndex(form, id);
    ListType *list = FrmGetObjectPtr(form, index);
    RectangleType r;
    Char *p;
    Char name[24];

    FrmGetObjectBounds(form, index, &r);
    p = field(probeResult, r.topLeft.x);
    p = field(p, r.topLeft.y);
    p = field(p, r.extent.x);
    p = field(p, r.extent.y);
    p = field(p, LstGetSelection(list));
    p = field(p, LstGetNumberOfItems(list));
    p = field(p, LstGetVisibleItems(list));
    p = field(p, list->topItem);
    p = field(p, answer);
    StrPrintF(name, "%d %s %d", step++, what, id);
    probe("list", name, probeResult);
    picture(name);
}

static void change(UInt16 id, const Char *what, Int16 arg)
{
    UInt16 index = FrmGetObjectIndex(form, id);
    ListType *list = FrmGetObjectPtr(form, index);
    Int16 answer = 0;

    switch (what[0]) {
    case 's':
        if (what[1] == 'e')
            LstSetSelection(list, arg);
        else if (what[1] == 'c')
            answer = LstScrollList(list, arg < 0 ? winUp : winDown, arg < 0 ? -arg : arg);
        else
            FrmShowObject(form, index);
        break;
    case 'n':
        LstSetSelection(list, noListSelection);
        break;
    case 'v':
        LstMakeItemVisible(list, arg);
        break;
    case 't':
        LstSetTopItem(list, arg);
        break;
    case 'h':
        if (what[1] == 'e')
            LstSetHeight(list, arg);
        else
            FrmHideObject(form, index);
        break;
    case 'c':
        LstSetListChoices(list, (Char **) others, arg);
        break;
    case 'p':
        LstSetPosition(list, 6 + 40 * (arg & 1), 20 + 30 * (arg >> 1));
        break;
    case 'e':
        LstEraseList(list);
        break;
    case 'd':
        LstDrawList(list);
        break;
    }
    state(what, id, answer);
}

static void open(UInt16 id)
{
    UInt16 i;

    form = FrmInitForm(id);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    for (i = 1; i < 5; i++)
        state("made", id + i, 0);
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
    change(2004, "none", 0);
    change(2004, "position", 3);
    change(2001, "scroll", 1);
    change(2001, "scroll", 1);
    change(2001, "scroll", -1);
    change(2002, "select", 3);
    change(2004, "height", 6);
    change(2002, "scroll", 5);
    leave();
    open(2100);
    change(2101, "top", 2);
    change(2102, "draw", 0);
    change(2104, "select", 4);
    change(2103, "height", 5);
    change(2101, "erase", 0);
    change(2103, "select", 0);
    change(2104, "height", 5);
    change(2102, "top", 2);
    leave();
    open(2200);
    change(2201, "top", 6);
    change(2202, "visible", 1);
    change(2204, "choices", 1);
    change(2203, "scroll", 1);
    change(2201, "height", 6);
    change(2202, "position", 2);
    change(2201, "show", 0);
    change(2203, "select", 1);
    leave();
    open(2300);
    change(2304, "select", 6);
    change(2301, "select", 0);
    change(2304, "visible", 1);
    change(2304, "draw", 0);
    change(2302, "hide", 0);
    change(2301, "show", 0);
    change(2302, "hide", 0);
    change(2302, "visible", 6);
    leave();
    open(2400);
    change(2403, "scroll", -1);
    change(2401, "show", 0);
    change(2402, "select", 5);
    change(2401, "select", 7);
    change(2403, "show", 0);
    change(2402, "position", 1);
    change(2404, "erase", 0);
    change(2404, "choices", 2);
    leave();
    open(2500);
    change(2501, "visible", 10);
    change(2504, "position", 2);
    change(2502, "none", 0);
    change(2503, "top", 0);
    change(2504, "position", 2);
    change(2504, "top", 4);
    change(2503, "scroll", -1);
    change(2504, "hide", 0);
    leave();
    open(2600);
    change(2603, "show", 0);
    change(2603, "draw", 0);
    change(2602, "select", 2);
    change(2602, "hide", 0);
    change(2601, "visible", 3);
    change(2603, "select", 0);
    change(2604, "show", 0);
    change(2603, "select", 0);
    leave();
    open(2700);
    change(2701, "scroll", -3);
    change(2702, "select", 7);
    change(2704, "height", 5);
    change(2703, "draw", 0);
    change(2701, "position", 0);
    change(2701, "show", 0);
    change(2702, "top", 6);
    change(2704, "hide", 0);
    leave();

    probeEnd();
    return 0;
}
