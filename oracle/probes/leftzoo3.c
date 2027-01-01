/*
 * Calls of the form's arrows, a gadget's data, the insertion point's
 * height, a table's scroll bar, bounds and fonts, the keys' mask and the
 * active state, in a pseudo-random order, seed 3: 90 of them. After each,
 * what the arrows are and say, the insertion point, the table's word of
 * attributes and bounds, and the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

/* The headers have taken its name away. */
const UInt8 *values(void) SYS_TRAP(0xA296);

static FormType *form;
static TableType *table;
static FormActiveStateType kept[2];
static UInt32 last;
static UInt16 step;

static UInt16 at(UInt16 id)
{
    return FrmGetObjectIndex(form, id);
}

static void *object(UInt16 id)
{
    return FrmGetObjectPtr(form, at(id));
}

static __attribute__((unused)) void bounds(Int16 x, Int16 y, Int16 w, Int16 h)
{
    RectangleType r;

    RctSetRectangle(&r, x, y, w, h);
    TblSetBounds(table, &r);
}

static __attribute__((unused)) void mask(UInt32 keys)
{
    last = KeySetMask(keys);
}

static __attribute__((unused)) void caseless(UInt16 from)
{
    const UInt8 *all = values();
    UInt16 i;

    last = 0;
    for (i = 0; i < 4; i++)
        last = last << 8 | all[(from + i) & 255];
}

static Char *put(Char *p, Int32 n)
{
    p = probeNumber(p, n);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void told(const Char *what)
{
    Char name[30];
    Char *p = probeResult;
    Int16 x, y;
    UInt16 i;
    RectangleType r;
    Boolean on = InsPtEnabled();

    StrPrintF(name, "%d %s", step++, what);
    for (i = 2004; i < 2006; i++) {
        p = put(p, *(UInt16 *) ((UInt8 *) object(i) + 14));
        p = put(p, *CtlGetLabel(object(i)));
        p = put(p, CtlEnabled(object(i)));
    }
    InsPtGetLocation(&x, &y);
    p = put(p, x);
    p = put(p, y);
    p = put(p, InsPtGetHeight());
    p = put(p, on);
    p = put(p, *(UInt16 *) ((UInt8 *) table + 10));
    TblGetBounds(table, &r);
    p = put(p, r.topLeft.x);
    p = put(p, r.topLeft.y);
    p = put(p, r.extent.x);
    p = put(p, r.extent.y);
    p = put(p, TblGetItemFont(table, 1, 1));
    p = put(p, (Int32) FrmGetGadgetData(form, at(2003)));
    p = put(p, FrmGetFocus(form));
    p = put(p, FrmGetActiveForm() == form);
    put(p, last);
    probe("left", name, probeResult);
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    table = object(2001);
    for (i = 0; i < 5; i++) {
        TblSetItemStyle(table, i, 0, labelTableItem);
        TblSetItemPtr(table, i, 0, "Label");
        TblSetItemStyle(table, i, 1, numericTableItem);
        TblSetItemInt(table, i, 1, i * 37);
    }
    TblSetColumnUsable(table, 0, true);
    TblSetColumnUsable(table, 1, true);
    FrmActiveState(&kept[0], true);
    FrmActiveState(&kept[1], true);
    told("made");
    FrmDrawForm(form);
    told("open");
    bounds(38, 16, 100, 20);
    told("bounds");
    mask(~0UL);
    told("mask");
    FldInsert(object(2002), "W", 1);
    told("text");
    InsPtEnable(0);
    told("caret");
    FldReleaseFocus(object(2002));
    told("focus");
    caseless(32);
    told("caseless");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 3);
    told("scrollers");
    InsPtEnable(1);
    told("caret");
    caseless(68);
    told("caseless");
    InsPtSetLocation(9, 34);
    told("place");
    bounds(16, 37, 95, 60);
    told("bounds");
    InsPtSetHeight(24);
    told("height");
    InsPtEnable(1);
    told("caret");
    FrmActiveState(&kept[0], false);
    told("state");
    FrmDrawForm(form);
    told("draw");
    FrmActiveState(&kept[1], true);
    told("state");
    FldInsert(object(2002), "W", 1);
    told("text");
    InsPtSetHeight(1);
    told("height");
    bounds(5, 27, 48, 33);
    told("bounds");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2005), at(2004), 2, 0);
    told("scrollers");
    InsPtEnable(1);
    told("caret");
    FrmSetGadgetData(form, at(2003), (void *) 154673980UL);
    told("gadget");
    InsPtSetHeight(1);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    FrmActiveState(&kept[0], true);
    told("state");
    InsPtSetHeight(14);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 2);
    told("scrollers");
    InsPtEnable(1);
    told("caret");
    TblSetItemFont(table, 3, 0, 2);
    told("font");
    TblHasScrollBar(table, 2);
    told("bar");
    InsPtSetHeight(0);
    told("height");
    TblHasScrollBar(table, 0);
    told("bar");
    InsPtEnable(0);
    told("caret");
    FldReleaseFocus(object(2002));
    told("focus");
    InsPtSetLocation(155, 71);
    told("place");
    caseless(11);
    told("caseless");
    FrmActiveState(&kept[0], false);
    told("state");
    FrmSetGadgetData(form, at(2003), (void *) 1282633139UL);
    told("gadget");
    FrmActiveState(&kept[0], false);
    told("state");
    CtlSetEnabled(object(2005), 1);
    told("enabled");
    FrmActiveState(&kept[1], false);
    told("state");
    FrmUpdateScrollers(form, at(2005), at(2004), 3, 3);
    told("scrollers");
    FrmUpdateScrollers(form, at(2005), at(2004), 1, 3);
    told("scrollers");
    FrmSetGadgetData(form, at(2003), (void *) 1407832018UL);
    told("gadget");
    CtlSetEnabled(object(2005), 0);
    told("enabled");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 1);
    told("scrollers");
    bounds(5, 26, 123, 11);
    told("bounds");
    FrmActiveState(&kept[1], true);
    told("state");
    FrmUpdateScrollers(form, at(2005), at(2004), 1, 1);
    told("scrollers");
    FrmActiveState(&kept[1], false);
    told("state");
    FldGrabFocus(object(2002));
    told("focus");
    FrmActiveState(&kept[1], false);
    told("state");
    TblSetItemFont(table, 3, 1, 7);
    told("font");
    InsPtSetHeight(40);
    told("height");
    TblHasScrollBar(table, 0);
    told("bar");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 2);
    told("scrollers");
    TblSetItemFont(table, 4, 0, 0);
    told("font");
    caseless(147);
    told("caseless");
    mask(~0UL);
    told("mask");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 2);
    told("scrollers");
    InsPtSetHeight(30);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 0);
    told("scrollers");
    InsPtSetHeight(12);
    told("height");
    mask(0);
    told("mask");
    InsPtSetLocation(50, 31);
    told("place");
    mask(~0UL);
    told("mask");
    FrmShowObject(form, at(2005));
    told("usable");
    bounds(3, 24, 71, 20);
    told("bounds");
    FrmActiveState(&kept[0], false);
    told("state");
    InsPtSetHeight(0);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    bounds(5, 32, 104, 33);
    told("bounds");
    InsPtSetHeight(14);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 0);
    told("scrollers");
    FrmActiveState(&kept[1], false);
    told("state");
    FrmHideObject(form, at(2005));
    told("usable");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 2);
    told("scrollers");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    bounds(2, 35, 95, 0);
    told("bounds");
    InsPtSetLocation(80, 107);
    told("place");
    FldInsert(object(2002), "gypsy quay ", 1);
    told("text");
    FrmHideObject(form, at(2003));
    told("usable");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 3);
    told("scrollers");
    TblSetItemFont(table, 0, 1, 0);
    told("font");
    probeEnd();
    return 0;
}
