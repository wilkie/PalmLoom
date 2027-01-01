/*
 * Calls of the form's arrows, a gadget's data, the insertion point's
 * height, a table's scroll bar, bounds and fonts, the keys' mask and the
 * active state, in a pseudo-random order, seed 1: 90 of them. After each,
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
    bounds(30, 36, 88, 11);
    told("bounds");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    FrmActiveState(&kept[1], false);
    told("state");
    caseless(52);
    told("caseless");
    InsPtSetHeight(0);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    caseless(113);
    told("caseless");
    bounds(35, 23, 84, 11);
    told("bounds");
    TblRedrawTable(table);
    told("draw");
    InsPtSetHeight(20);
    told("height");
    mask(~0UL);
    told("mask");
    FrmSetFocus(form, at(2002));
    told("focus");
    caseless(216);
    told("caseless");
    TblSetItemFont(table, 2, 1, 7);
    told("font");
    TblSetItemFont(table, 4, 0, 7);
    told("font");
    FrmHideObject(form, at(2005));
    told("usable");
    InsPtSetLocation(22, 112);
    told("place");
    TblEraseTable(table);
    told("draw");
    TblSetItemFont(table, 2, 1, 0);
    told("font");
    bounds(19, 38, 118, 55);
    told("bounds");
    FrmActiveState(&kept[0], true);
    told("state");
    TblSetItemFont(table, 0, 0, 1);
    told("font");
    InsPtEnable(1);
    told("caret");
    InsPtSetLocation(68, 140);
    told("place");
    FrmActiveState(&kept[1], true);
    told("state");
    TblSetItemFont(table, 3, 0, 7);
    told("font");
    InsPtSetLocation(129, 105);
    told("place");
    bounds(26, 27, 40, 55);
    told("bounds");
    mask(~(keyBitHard1 | keyBitPageUp));
    told("mask");
    FrmActiveState(&kept[0], true);
    told("state");
    mask(0);
    told("mask");
    mask(0);
    told("mask");
    TblDrawTable(table);
    told("draw");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    FrmSetGadgetData(form, at(2003), (void *) 792894693UL);
    told("gadget");
    InsPtSetLocation(17, 42);
    told("place");
    CtlSetEnabled(object(2005), 0);
    told("enabled");
    FrmDrawForm(form);
    told("draw");
    bounds(31, 31, 54, 0);
    told("bounds");
    InsPtSetHeight(14);
    told("height");
    TblHasScrollBar(table, 1);
    told("bar");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    FrmSetFocus(form, noFocus);
    told("focus");
    TblSetItemFont(table, 3, 1, 7);
    told("font");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    InsPtSetHeight(1);
    told("height");
    InsPtSetHeight(5);
    told("height");
    TblHasScrollBar(table, 0);
    told("bar");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 1);
    told("scrollers");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    FrmShowObject(form, at(2005));
    told("usable");
    FrmActiveState(&kept[0], false);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    InsPtSetHeight(12);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    InsPtSetHeight(11);
    told("height");
    FrmSetGadgetData(form, at(2003), (void *) 1628796354UL);
    told("gadget");
    mask(~(keyBitHard1 | keyBitPageUp));
    told("mask");
    mask(0);
    told("mask");
    caseless(43);
    told("caseless");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    InsPtSetHeight(14);
    told("height");
    InsPtSetHeight(1);
    told("height");
    InsPtSetHeight(40);
    told("height");
    FldInsert(object(2002), "a", 1);
    told("text");
    InsPtSetHeight(20);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    FrmSetGadgetData(form, at(2003), (void *) 1269388787UL);
    told("gadget");
    FrmActiveState(&kept[1], false);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    FrmShowObject(form, at(2005));
    told("usable");
    bounds(15, 21, 53, 33);
    told("bounds");
    InsPtEnable(1);
    told("caret");
    FrmSetGadgetData(form, at(2003), (void *) 1350594305UL);
    told("gadget");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2005), at(2004), 1, 1);
    told("scrollers");
    InsPtEnable(1);
    told("caret");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    FrmSetGadgetData(form, at(2003), (void *) 2013996505UL);
    told("gadget");
    FrmDrawForm(form);
    told("draw");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    FrmHideObject(form, at(2004));
    told("usable");
    FrmSetGadgetData(form, at(2003), (void *) 1923725476UL);
    told("gadget");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    FrmShowObject(form, at(2003));
    told("usable");
    probeEnd();
    return 0;
}
