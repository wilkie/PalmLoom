/*
 * Calls of the form's arrows, a gadget's data, the insertion point's
 * height, a table's scroll bar, bounds and fonts, the keys' mask and the
 * active state, in a pseudo-random order, seed 8: 110 of them. After each,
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
    FrmShowObject(form, at(2004));
    told("usable");
    FrmHideObject(form, at(2004));
    told("usable");
    bounds(29, 28, 103, 55);
    told("bounds");
    FrmShowObject(form, at(2001));
    told("usable");
    FrmHideObject(form, at(2003));
    told("usable");
    TblHasScrollBar(table, 0);
    told("bar");
    caseless(132);
    told("caseless");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 3);
    told("scrollers");
    FrmUpdateScrollers(form, at(2005), at(2004), 1, 2);
    told("scrollers");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 0);
    told("scrollers");
    FldInsert(object(2002), "a", 1);
    told("text");
    caseless(146);
    told("caseless");
    mask(~(keyBitHard1 | keyBitPageUp));
    told("mask");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 2);
    told("scrollers");
    FldInsert(object(2002), "W", 1);
    told("text");
    FrmSetFocus(form, noFocus);
    told("focus");
    InsPtSetHeight(14);
    told("height");
    TblSetItemFont(table, 4, 0, 1);
    told("font");
    InsPtSetLocation(3, 75);
    told("place");
    InsPtSetHeight(12);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    FldInsert(object(2002), "a", 1);
    told("text");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    InsPtSetHeight(0);
    told("height");
    InsPtEnable(0);
    told("caret");
    FrmActiveState(&kept[0], true);
    told("state");
    TblHasScrollBar(table, 0);
    told("bar");
    TblHasScrollBar(table, 2);
    told("bar");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    FrmEraseForm(form);
    told("draw");
    TblSetItemFont(table, 1, 1, 1);
    told("font");
    FrmActiveState(&kept[0], true);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 2);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 2);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    bounds(5, 22, 117, 11);
    told("bounds");
    bounds(9, 28, 55, 0);
    told("bounds");
    FrmActiveState(&kept[0], false);
    told("state");
    TblSetItemFont(table, 3, 1, 2);
    told("font");
    bounds(3, 22, 46, 33);
    told("bounds");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 0);
    told("scrollers");
    FldInsert(object(2002), "W", 1);
    told("text");
    TblHasScrollBar(table, 3);
    told("bar");
    FrmActiveState(&kept[0], false);
    told("state");
    TblSetItemFont(table, 4, 0, 0);
    told("font");
    InsPtSetHeight(1);
    told("height");
    caseless(206);
    told("caseless");
    FrmShowObject(form, at(2003));
    told("usable");
    TblHasScrollBar(table, 3);
    told("bar");
    InsPtSetHeight(30);
    told("height");
    InsPtSetLocation(27, 50);
    told("place");
    bounds(24, 34, 79, 11);
    told("bounds");
    InsPtSetHeight(40);
    told("height");
    InsPtEnable(1);
    told("caret");
    FrmActiveState(&kept[1], true);
    told("state");
    bounds(17, 21, 48, 33);
    told("bounds");
    caseless(214);
    told("caseless");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 2);
    told("scrollers");
    FrmSetGadgetData(form, at(2003), (void *) 1768680009UL);
    told("gadget");
    FrmShowObject(form, at(2005));
    told("usable");
    TblSetItemFont(table, 1, 0, 1);
    told("font");
    InsPtSetLocation(27, 28);
    told("place");
    InsPtEnable(1);
    told("caret");
    CtlSetEnabled(object(2005), 0);
    told("enabled");
    FrmUpdateScrollers(form, at(2005), at(2004), 1, 3);
    told("scrollers");
    FrmSetGadgetData(form, at(2003), (void *) 409893584UL);
    told("gadget");
    bounds(18, 34, 51, 11);
    told("bounds");
    FrmActiveState(&kept[0], false);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 1);
    told("scrollers");
    FrmHideObject(form, at(2002));
    told("usable");
    FrmUpdateScrollers(form, at(2005), at(2004), 1, 0);
    told("scrollers");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    InsPtEnable(1);
    told("caret");
    caseless(51);
    told("caseless");
    mask(0);
    told("mask");
    InsPtSetHeight(14);
    told("height");
    caseless(55);
    told("caseless");
    FrmUpdateScrollers(form, at(2005), at(2004), 3, 1);
    told("scrollers");
    CtlSetEnabled(object(2005), 1);
    told("enabled");
    FrmShowObject(form, at(2003));
    told("usable");
    FldInsert(object(2002), "a", 1);
    told("text");
    FrmShowObject(form, at(2001));
    told("usable");
    CtlSetEnabled(object(2004), 0);
    told("enabled");
    bounds(28, 34, 125, 55);
    told("bounds");
    InsPtSetHeight(20);
    told("height");
    FrmActiveState(&kept[1], false);
    told("state");
    caseless(158);
    told("caseless");
    FrmSetGadgetData(form, at(2003), (void *) 549281816UL);
    told("gadget");
    FrmSetGadgetData(form, at(2003), (void *) 1241847292UL);
    told("gadget");
    FrmShowObject(form, at(2001));
    told("usable");
    FrmSetFocus(form, at(2002));
    told("focus");
    InsPtSetHeight(0);
    told("height");
    FrmUpdateScrollers(form, at(2005), at(2004), 1, 1);
    told("scrollers");
    InsPtEnable(1);
    told("caret");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    FrmActiveState(&kept[1], true);
    told("state");
    InsPtSetLocation(153, 94);
    told("place");
    InsPtSetLocation(81, 26);
    told("place");
    bounds(15, 31, 86, 55);
    told("bounds");
    InsPtSetLocation(109, 95);
    told("place");
    caseless(72);
    told("caseless");
    FldInsert(object(2002), "a", 1);
    told("text");
    FrmHideObject(form, at(2002));
    told("usable");
    bounds(19, 20, 122, 20);
    told("bounds");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 3);
    told("scrollers");
    FrmSetGadgetData(form, at(2003), (void *) 1273279226UL);
    told("gadget");
    InsPtSetHeight(21);
    told("height");
    probeEnd();
    return 0;
}
