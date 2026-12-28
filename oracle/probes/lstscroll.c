/*
 * LstScrollList: a list of ten items, three shown, scrolled down and up by
 * one, a page, more than a page, past its ends, by none; its second item
 * selected, in view and out of it. Then a list with room to spare, and one
 * its program draws, each item it is asked for recorded. After each, what
 * is answered, the first item shown, how many are visible, and a picture.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static ListType *list(UInt16 id)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

/* An item drawn by the program: which, and where. */
static void draw(Int16 item, RectangleType *bounds, Char **texts)
{
    Char args[20], *p;

    probeNumber(args, item);
    p = probeNumber(probeResult, bounds->topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, bounds->topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, bounds->extent.x);
    *p++ = ' ';
    probeNumber(p, bounds->extent.y);
    probe("draw item", args, probeResult);
    WinDrawLine(bounds->topLeft.x, bounds->topLeft.y + item, bounds->topLeft.x + 10,
        bounds->topLeft.y + item);
}

static void scroll(const Char *name, UInt16 id, WinDirectionType way, Int16 count)
{
    probeNote(name);
    number("LstScrollList", name, LstScrollList(list(id), way, count));
    number("top item", name, list(id)->topItem);
    number("visible", name, LstGetVisibleItems(list(id)));
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    LstSetSelection(list(2001), 1);
    LstSetSelection(list(2002), 0);
    LstSetSelection(list(2003), noListSelection);
    FrmDrawForm(form);
    picture("drawn");
    scroll("down one", 2001, winDown, 1);
    scroll("down none", 2001, winDown, 0);
    scroll("down two", 2001, winDown, 2);
    scroll("up two", 2001, winUp, 2);
    scroll("down past", 2001, winDown, 20);
    scroll("down at end", 2001, winDown, 1);
    scroll("up five", 2001, winUp, 5);
    scroll("up past", 2001, winUp, 20);
    scroll("up at top", 2001, winUp, 1);
    scroll("down three", 2001, winDown, 3);
    scroll("room to spare", 2002, winDown, 1);
    LstSetDrawFunction(list(2003), draw);
    scroll("own down", 2003, winDown, 1);
    scroll("own down more", 2003, winDown, 3);
    scroll("own up", 2003, winUp, 2);
    LstEraseList(list(2001));
    scroll("erased", 2001, winDown, 1);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
