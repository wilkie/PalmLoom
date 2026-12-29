/*
 * A list of eight items drawn by LstDrawList over lines, and again, under
 * each of several states: as its form has it, its height no number of
 * rows, less than one, and none; not usable; its attribute hasScrollBar
 * set; its first item past its last page and past its end; no item texts;
 * no items; and a function of the probe's to draw them. Then LstScrollList
 * up and down in some of those, LstMakeItemVisible, LstSetTopItem and
 * LstEraseList. On the release ROM alone: the debug one stops at a list
 * scrolled past its end. The screen by hash after each (picture.h), its first
 * item, its selection and its attributes.
 */

#include "probe.h"
#include "picture.h"

static ListType *list;
static UInt16 calls;

static void lines(void)
{
    Coord y;

    for (y = 17; y < 160; y += 3)
        WinDrawLine(0, y, 159, y);
}

static void draw(Int16 item, RectangleType *bounds, Char **texts)
{
    Char digit = '0' + item;

    calls++;
    WinDrawChars(&digit, 1, bounds->topLeft.x + item * 9, bounds->topLeft.y);
}

static void say(const Char *what)
{
    Char *p = probeNumber(probeResult, list->topItem);

    *p++ = ' ';
    p = probeNumber(p, list->currentItem);
    *p++ = ' ';
    p = probeNumber(p, *(UInt16 *)&list->attr);
    *p++ = ' ';
    p = probeNumber(p, calls);
    *p++ = ' ';
    p = probeNumber(p, LstGetVisibleItems(list));
    *p = 0;
    calls = 0;
    probe("list", what, probeResult);
    picture(what);
}

static void each(const Char *name)
{
    Char what[60];

    lines();
    LstDrawList(list);
    say(name);
    lines();
    LstDrawList(list);
    StrCopy(what, name);
    StrCat(what, ", again");
    say(what);
}

static void scroll(const Char *name, WinDirectionType way, Int16 by)
{
    probe("LstScrollList", name, LstScrollList(list, way, by) ? "yes" : "no");
    say(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    Char **texts;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3980);
    FrmSetActiveForm(form);
    list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3981));
    texts = list->itemsText;

    each("first");
    list->topItem = 2;
    list->currentItem = 3;
    each("scrolled to 2");
    list->bounds.extent.y = 39;
    each("39 high");
    scroll("down, 39 high", winDown, 2);
    scroll("up, 39 high", winUp, 1);
    list->bounds.extent.y = 5;
    each("5 high");
    scroll("down, 5 high", winDown, 1);
    LstMakeItemVisible(list, 6);
    say("6 visible, 5 high");
    LstSetTopItem(list, 7);
    say("7 the first, 5 high");
    list->bounds.extent.y = 44;
    list->topItem = 0;
    list->currentItem = -1;
    list->attr.usable = false;
    each("not usable");
    list->attr.usable = true;
    list->attr.hasScrollBar = true;
    each("scroll bar");
    list->topItem = 2;
    each("scroll bar, scrolled to 2");
    scroll("scroll bar, down", winDown, 1);
    scroll("scroll bar, up", winUp, 9);
    list->attr.hasScrollBar = false;
    list->currentItem = 7;
    list->topItem = 4;
    list->numItems = 6;
    each("past its end");
    list->numItems = 8;
    list->topItem = 0;
    list->itemsText = NULL;
    each("no texts");
    list->drawItemsCallback = draw;
    each("no texts, drawn");
    list->itemsText = texts;
    list->currentItem = 1;
    each("drawn");
    scroll("drawn, down 2", winDown, 2);
    scroll("drawn, down 9", winDown, 9);
    scroll("drawn, down again", winDown, 1);
    scroll("drawn, up 3", winUp, 3);
    scroll("drawn, by none", winUp, 0);
    list->numItems = 0;
    list->topItem = 0;
    each("no items, drawn");
    list->drawItemsCallback = NULL;
    each("no items");
    list->currentItem = -1;
    list->bounds.extent.y = 0;
    each("no items, none high");
    list->numItems = 8;
    list->bounds.extent.y = 44;
    lines();
    LstEraseList(list);
    say("erased");
    LstEraseList(list);
    say("erased again");
    probeEnd();
    return 0;
}
