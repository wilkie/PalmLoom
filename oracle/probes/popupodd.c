/*
 * A list of eight items popped up by LstPopupList in each of several
 * states: as it is; from 155 to 160 wide; past the screen's edges and
 * before them; a height no number of rows; taller than the screen; its
 * attribute hasScrollBar set; no item texts; none current, scrolled; in
 * the large font. The screen while it is up by hash (picture.h), the host
 * tapping off it after; and its bounds, first item, selection and
 * attributes once it is gone, and the screen then.
 */

#include "probe.h"
#define PICTURE_LATER
#include "picture.h"

static ListType *list;

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void pop(const Char *name, Coord x, Coord y, Coord wide, Coord tall)
{
    Char *p;
    Int16 chosen;

    list->bounds.topLeft.x = x;
    list->bounds.topLeft.y = y;
    list->bounds.extent.x = wide;
    list->bounds.extent.y = tall;
    pictureLater(name, 400);
    probe("pen", "tap 80 159 after 700", "100");
    chosen = LstPopupList(list);
    p = next(probeResult, chosen);
    p = next(p, list->bounds.topLeft.x);
    p = next(p, list->bounds.topLeft.y);
    p = next(p, list->topItem);
    p = next(p, list->currentItem);
    next(p, *(UInt16 *)&list->attr);
    probe("LstPopupList", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3985);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3986));

    pop("as it is", 30, 40, 60, 44);
    pop("155 wide", 0, 40, 155, 44);
    pop("156 wide", 4, 40, 156, 44);
    pop("157 wide", 0, 40, 157, 44);
    pop("157 wide, from 1", 1, 40, 157, 44);
    pop("158 wide", 0, 40, 158, 44);
    pop("160 wide", 0, 40, 160, 44);
    pop("past the right", 130, 40, 60, 44);
    pop("before the left", -20, -9, 60, 44);
    list->topItem = 3;
    list->currentItem = 4;
    pop("39 high", 30, 40, 60, 39);
    list->attr.hasScrollBar = true;
    pop("scroll bar", 30, 40, 60, 44);
    list->attr.hasScrollBar = false;
    list->currentItem = -1;
    pop("none current", 30, 40, 60, 44);
    list->font = largeFont;
    pop("large", 30, 40, 60, 44);
    list->font = stdFont;
    list->itemsText = NULL;
    pop("no texts", 30, 40, 60, 44);
    picture("after");
    probeEnd();
    return 0;
}
