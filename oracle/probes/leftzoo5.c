/*
 * Calls of the form's arrows, a gadget's data, the insertion point's
 * height, a table's scroll bar, bounds and fonts, the keys' mask and the
 * active state, in a pseudo-random order, seed 5: 110 of them. After each,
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
    caseless(238);
    told("caseless");
    FrmShowObject(form, at(2004));
    told("usable");
    InsPtSetLocation(63, 97);
    told("place");
    mask(~0UL);
    told("mask");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    InsPtEnable(0);
    told("caret");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    InsPtSetHeight(11);
    told("height");
    mask(~0UL);
    told("mask");
    FldInsert(object(2002), "gypsy quay ", 1);
    told("text");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    FrmSetGadgetData(form, at(2003), (void *) 1425304169UL);
    told("gadget");
    InsPtSetHeight(40);
    told("height");
    TblDrawTable(table);
    told("draw");
    InsPtSetHeight(12);
    told("height");
    bounds(11, 31, 100, 60);
    told("bounds");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 2);
    told("scrollers");
    TblHasScrollBar(table, 0);
    told("bar");
    FrmActiveState(&kept[1], true);
    told("state");
    FldInsert(object(2002), "W", 1);
    told("text");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 2);
    told("scrollers");
    InsPtSetLocation(118, 27);
    told("place");
    FrmActiveState(&kept[1], true);
    told("state");
    TblHasScrollBar(table, 1);
    told("bar");
    InsPtSetHeight(5);
    told("height");
    InsPtSetHeight(24);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    caseless(41);
    told("caseless");
    FrmActiveState(&kept[0], true);
    told("state");
    caseless(128);
    told("caseless");
    bounds(9, 17, 121, 0);
    told("bounds");
    bounds(13, 20, 112, 11);
    told("bounds");
    FrmSetFocus(form, at(2002));
    told("focus");
    CtlSetEnabled(object(2005), 1);
    told("enabled");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    bounds(33, 30, 102, 60);
    told("bounds");
    caseless(245);
    told("caseless");
    FrmSetGadgetData(form, at(2003), (void *) 2018981783UL);
    told("gadget");
    InsPtEnable(0);
    told("caret");
    InsPtEnable(1);
    told("caret");
    bounds(11, 18, 102, 20);
    told("bounds");
    TblSetItemFont(table, 0, 1, 0);
    told("font");
    InsPtSetHeight(24);
    told("height");
    FldInsert(object(2002), "gypsy quay ", 1);
    told("text");
    FldInsert(object(2002), "gypsy quay ", 1);
    told("text");
    FrmActiveState(&kept[1], false);
    told("state");
    InsPtSetHeight(21);
    told("height");
    InsPtSetHeight(14);
    told("height");
    FrmSetGadgetData(form, at(2003), (void *) 1754361096UL);
    told("gadget");
    InsPtSetLocation(115, 93);
    told("place");
    InsPtSetHeight(24);
    told("height");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    bounds(5, 39, 125, 60);
    told("bounds");
    TblHasScrollBar(table, 2);
    told("bar");
    FrmActiveState(&kept[1], false);
    told("state");
    caseless(100);
    told("caseless");
    CtlSetEnabled(object(2005), 0);
    told("enabled");
    FrmShowObject(form, at(2001));
    told("usable");
    FrmShowObject(form, at(2004));
    told("usable");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    mask(~(keyBitHard1 | keyBitPageUp));
    told("mask");
    bounds(24, 37, 118, 0);
    told("bounds");
    FrmActiveState(&kept[0], false);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 2);
    told("scrollers");
    InsPtSetHeight(12);
    told("height");
    mask(keyBitHard1);
    told("mask");
    InsPtSetLocation(107, 104);
    told("place");
    FrmActiveState(&kept[1], true);
    told("state");
    CtlSetEnabled(object(2005), 1);
    told("enabled");
    FrmShowObject(form, at(2002));
    told("usable");
    TblRedrawTable(table);
    told("draw");
    FrmUpdateScrollers(form, at(2005), at(2004), 2, 2);
    told("scrollers");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 0);
    told("scrollers");
    TblHasScrollBar(table, 0);
    told("bar");
    InsPtSetHeight(20);
    told("height");
    InsPtEnable(1);
    told("caret");
    FrmActiveState(&kept[1], false);
    told("state");
    FrmSetGadgetData(form, at(2003), (void *) 84487677UL);
    told("gadget");
    InsPtSetHeight(21);
    told("height");
    InsPtSetHeight(21);
    told("height");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 1);
    told("scrollers");
    InsPtSetHeight(5);
    told("height");
    InsPtEnable(1);
    told("caret");
    mask(~0UL);
    told("mask");
    bounds(15, 31, 74, 11);
    told("bounds");
    caseless(150);
    told("caseless");
    bounds(33, 36, 117, 60);
    told("bounds");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    mask(keyBitHard1);
    told("mask");
    caseless(237);
    told("caseless");
    InsPtSetLocation(151, 33);
    told("place");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 0);
    told("scrollers");
    FrmEraseForm(form);
    told("draw");
    FrmHideObject(form, at(2001));
    told("usable");
    FrmActiveState(&kept[1], false);
    told("state");
    InsPtEnable(1);
    told("caret");
    bounds(19, 16, 128, 33);
    told("bounds");
    FrmActiveState(&kept[1], false);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 2);
    told("scrollers");
    bounds(34, 20, 94, 55);
    told("bounds");
    mask(0);
    told("mask");
    caseless(136);
    told("caseless");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 3);
    told("scrollers");
    TblHasScrollBar(table, 0);
    told("bar");
    FldInsert(object(2002), "a", 1);
    told("text");
    FrmUpdateScrollers(form, at(2005), at(2004), 3, 0);
    told("scrollers");
    probeEnd();
    return 0;
}
