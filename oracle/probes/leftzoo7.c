/*
 * Calls of the form's arrows, a gadget's data, the insertion point's
 * height, a table's scroll bar, bounds and fonts, the keys' mask and the
 * active state, in a pseudo-random order, seed 7: 110 of them. After each,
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
    mask(keyBitHard1);
    told("mask");
    FrmActiveState(&kept[0], true);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 0);
    told("scrollers");
    FrmHideObject(form, at(2004));
    told("usable");
    FrmShowObject(form, at(2002));
    told("usable");
    TblHasScrollBar(table, 2);
    told("bar");
    FrmUpdateScrollers(form, at(2005), at(2004), 3, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 2);
    told("scrollers");
    FldInsert(object(2002), "W", 1);
    told("text");
    FrmActiveState(&kept[1], false);
    told("state");
    InsPtSetHeight(40);
    told("height");
    bounds(19, 23, 63, 60);
    told("bounds");
    FrmHideObject(form, at(2003));
    told("usable");
    bounds(28, 25, 117, 0);
    told("bounds");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    bounds(2, 37, 49, 55);
    told("bounds");
    FrmActiveState(&kept[1], false);
    told("state");
    FrmActiveState(&kept[1], true);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 3);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 2);
    told("scrollers");
    FrmDrawForm(form);
    told("draw");
    FldInsert(object(2002), "W", 1);
    told("text");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 2);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 2);
    told("scrollers");
    FrmSetGadgetData(form, at(2003), (void *) 1849076400UL);
    told("gadget");
    mask(~(keyBitHard1 | keyBitPageUp));
    told("mask");
    InsPtSetLocation(59, 38);
    told("place");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 3);
    told("scrollers");
    FrmHideObject(form, at(2003));
    told("usable");
    CtlSetEnabled(object(2005), 1);
    told("enabled");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 1);
    told("scrollers");
    FrmActiveState(&kept[0], true);
    told("state");
    bounds(25, 28, 90, 0);
    told("bounds");
    bounds(3, 22, 48, 11);
    told("bounds");
    bounds(7, 26, 116, 0);
    told("bounds");
    FrmUpdateScrollers(form, at(2005), at(2004), 1, 2);
    told("scrollers");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 0);
    told("scrollers");
    FrmShowObject(form, at(2002));
    told("usable");
    InsPtSetLocation(121, 31);
    told("place");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    InsPtSetHeight(5);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 3);
    told("scrollers");
    CtlSetEnabled(object(2004), 0);
    told("enabled");
    TblSetItemFont(table, 1, 0, 2);
    told("font");
    FldGrabFocus(object(2002));
    told("focus");
    TblSetItemFont(table, 1, 1, 1);
    told("font");
    mask(~0UL);
    told("mask");
    FrmActiveState(&kept[0], false);
    told("state");
    caseless(102);
    told("caseless");
    TblSetItemFont(table, 2, 0, 0);
    told("font");
    FrmSetGadgetData(form, at(2003), (void *) 1113145426UL);
    told("gadget");
    FrmHideObject(form, at(2002));
    told("usable");
    InsPtSetLocation(56, 26);
    told("place");
    FrmShowObject(form, at(2002));
    told("usable");
    FrmShowObject(form, at(2001));
    told("usable");
    FrmSetFocus(form, at(2002));
    told("focus");
    TblRedrawTable(table);
    told("draw");
    FldInsert(object(2002), "gypsy quay ", 1);
    told("text");
    TblHasScrollBar(table, 0);
    told("bar");
    caseless(237);
    told("caseless");
    InsPtEnable(1);
    told("caret");
    CtlSetEnabled(object(2004), 0);
    told("enabled");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 3);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 2);
    told("scrollers");
    mask(0);
    told("mask");
    FrmUpdateScrollers(form, at(2005), at(2004), 3, 1);
    told("scrollers");
    TblHasScrollBar(table, 1);
    told("bar");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 2);
    told("scrollers");
    FrmHideObject(form, at(2003));
    told("usable");
    TblHasScrollBar(table, 0);
    told("bar");
    caseless(234);
    told("caseless");
    FrmEraseForm(form);
    told("draw");
    FrmUpdateScrollers(form, at(2005), at(2004), 2, 0);
    told("scrollers");
    bounds(38, 16, 59, 11);
    told("bounds");
    FrmUpdateScrollers(form, at(2005), at(2004), 3, 0);
    told("scrollers");
    mask(keyBitHard1);
    told("mask");
    TblDrawTable(table);
    told("draw");
    mask(~0UL);
    told("mask");
    FrmShowObject(form, at(2005));
    told("usable");
    TblSetItemFont(table, 4, 0, 0);
    told("font");
    bounds(39, 32, 117, 55);
    told("bounds");
    FrmHideObject(form, at(2003));
    told("usable");
    mask(~0UL);
    told("mask");
    FldInsert(object(2002), "W", 1);
    told("text");
    bounds(26, 19, 90, 33);
    told("bounds");
    InsPtSetHeight(30);
    told("height");
    FrmShowObject(form, at(2005));
    told("usable");
    TblDrawTable(table);
    told("draw");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    bounds(6, 28, 102, 11);
    told("bounds");
    TblEraseTable(table);
    told("draw");
    FldInsert(object(2002), "W", 1);
    told("text");
    InsPtSetHeight(11);
    told("height");
    InsPtSetLocation(23, 93);
    told("place");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 0);
    told("scrollers");
    FldInsert(object(2002), "gypsy quay ", 1);
    told("text");
    TblSetItemFont(table, 4, 0, 0);
    told("font");
    FrmShowObject(form, at(2002));
    told("usable");
    FrmSetGadgetData(form, at(2003), (void *) 779757289UL);
    told("gadget");
    FrmSetGadgetData(form, at(2003), (void *) 1813567874UL);
    told("gadget");
    TblRedrawTable(table);
    told("draw");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 2);
    told("scrollers");
    FrmHideObject(form, at(2004));
    told("usable");
    bounds(21, 33, 93, 20);
    told("bounds");
    FrmActiveState(&kept[0], true);
    told("state");
    probeEnd();
    return 0;
}
