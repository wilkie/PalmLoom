/*
 * Calls of the form's arrows, a gadget's data, the insertion point's
 * height, a table's scroll bar, bounds and fonts, the keys' mask and the
 * active state, in a pseudo-random order, seed 4: 90 of them. After each,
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
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    mask(0);
    told("mask");
    FrmHideObject(form, at(2005));
    told("usable");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 3);
    told("scrollers");
    FrmSetGadgetData(form, at(2003), (void *) 830799655UL);
    told("gadget");
    CtlSetEnabled(object(2005), 1);
    told("enabled");
    FrmSetFocus(form, at(2002));
    told("focus");
    FrmActiveState(&kept[1], true);
    told("state");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    FrmSetGadgetData(form, at(2003), (void *) 1289545638UL);
    told("gadget");
    FrmUpdateScrollers(form, at(2005), at(2004), 3, 1);
    told("scrollers");
    TblSetItemFont(table, 3, 1, 2);
    told("font");
    TblHasScrollBar(table, 1);
    told("bar");
    FrmHideObject(form, at(2005));
    told("usable");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 1);
    told("scrollers");
    TblSetItemFont(table, 2, 0, 1);
    told("font");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 3);
    told("scrollers");
    bounds(11, 27, 95, 60);
    told("bounds");
    FrmActiveState(&kept[0], false);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 2);
    told("scrollers");
    FrmActiveState(&kept[0], false);
    told("state");
    CtlSetEnabled(object(2005), 1);
    told("enabled");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 0);
    told("scrollers");
    InsPtSetHeight(0);
    told("height");
    InsPtSetHeight(14);
    told("height");
    FrmUpdateScrollers(form, at(2005), at(2004), 3, 0);
    told("scrollers");
    InsPtSetHeight(21);
    told("height");
    InsPtSetHeight(12);
    told("height");
    InsPtEnable(1);
    told("caret");
    FrmActiveState(&kept[1], true);
    told("state");
    bounds(23, 27, 77, 55);
    told("bounds");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 3);
    told("scrollers");
    CtlSetEnabled(object(2004), 0);
    told("enabled");
    mask(~0UL);
    told("mask");
    InsPtSetHeight(1);
    told("height");
    TblSetItemFont(table, 3, 0, 7);
    told("font");
    FrmHideObject(form, at(2001));
    told("usable");
    bounds(14, 29, 96, 11);
    told("bounds");
    FrmSetFocus(form, noFocus);
    told("focus");
    bounds(2, 17, 72, 20);
    told("bounds");
    FrmShowObject(form, at(2001));
    told("usable");
    FrmSetGadgetData(form, at(2003), (void *) 1395924827UL);
    told("gadget");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 2);
    told("scrollers");
    InsPtEnable(1);
    told("caret");
    InsPtEnable(1);
    told("caret");
    FrmHideObject(form, at(2002));
    told("usable");
    FrmDrawForm(form);
    told("draw");
    TblHasScrollBar(table, 3);
    told("bar");
    FrmDrawForm(form);
    told("draw");
    InsPtEnable(0);
    told("caret");
    FrmSetGadgetData(form, at(2003), (void *) 191314904UL);
    told("gadget");
    InsPtEnable(1);
    told("caret");
    TblEraseTable(table);
    told("draw");
    FldInsert(object(2002), "W", 1);
    told("text");
    caseless(199);
    told("caseless");
    FrmShowObject(form, at(2004));
    told("usable");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    FrmShowObject(form, at(2004));
    told("usable");
    FrmEraseForm(form);
    told("draw");
    bounds(1, 18, 44, 60);
    told("bounds");
    FrmActiveState(&kept[1], false);
    told("state");
    FrmActiveState(&kept[0], false);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    InsPtEnable(1);
    told("caret");
    InsPtEnable(0);
    told("caret");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 0);
    told("scrollers");
    FldInsert(object(2002), "a", 1);
    told("text");
    FldReleaseFocus(object(2002));
    told("focus");
    TblHasScrollBar(table, 2);
    told("bar");
    CtlSetEnabled(object(2005), 0);
    told("enabled");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    bounds(16, 33, 40, 60);
    told("bounds");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 2);
    told("scrollers");
    bounds(33, 23, 92, 20);
    told("bounds");
    InsPtSetLocation(46, 0);
    told("place");
    FrmEraseForm(form);
    told("draw");
    InsPtSetHeight(40);
    told("height");
    InsPtSetHeight(40);
    told("height");
    FrmActiveState(&kept[1], true);
    told("state");
    FrmSetGadgetData(form, at(2003), (void *) 1460477810UL);
    told("gadget");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 1);
    told("scrollers");
    FrmDrawForm(form);
    told("draw");
    InsPtSetLocation(147, 89);
    told("place");
    TblDrawTable(table);
    told("draw");
    InsPtEnable(1);
    told("caret");
    FldGrabFocus(object(2002));
    told("focus");
    CtlSetEnabled(object(2005), 0);
    told("enabled");
    probeEnd();
    return 0;
}
