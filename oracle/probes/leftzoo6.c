/*
 * Calls of the form's arrows, a gadget's data, the insertion point's
 * height, a table's scroll bar, bounds and fonts, the keys' mask and the
 * active state, in a pseudo-random order, seed 6: 110 of them. After each,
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
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 3);
    told("scrollers");
    InsPtSetLocation(5, 69);
    told("place");
    bounds(26, 33, 109, 60);
    told("bounds");
    FrmUpdateScrollers(form, at(2005), at(2004), 2, 3);
    told("scrollers");
    caseless(45);
    told("caseless");
    TblHasScrollBar(table, 0);
    told("bar");
    InsPtSetLocation(64, 113);
    told("place");
    FldInsert(object(2002), "a", 1);
    told("text");
    FrmUpdateScrollers(form, at(2005), at(2004), 1, 3);
    told("scrollers");
    InsPtSetLocation(49, 131);
    told("place");
    FrmActiveState(&kept[1], true);
    told("state");
    FrmActiveState(&kept[1], false);
    told("state");
    FrmActiveState(&kept[0], true);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 1);
    told("scrollers");
    InsPtEnable(0);
    told("caret");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 1);
    told("scrollers");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    mask(keyBitHard1);
    told("mask");
    InsPtEnable(1);
    told("caret");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    FrmActiveState(&kept[0], false);
    told("state");
    FrmHideObject(form, at(2001));
    told("usable");
    InsPtEnable(1);
    told("caret");
    TblHasScrollBar(table, 1);
    told("bar");
    FldInsert(object(2002), "a", 1);
    told("text");
    caseless(231);
    told("caseless");
    bounds(1, 16, 108, 0);
    told("bounds");
    FrmSetGadgetData(form, at(2003), (void *) 805560075UL);
    told("gadget");
    FrmSetGadgetData(form, at(2003), (void *) 1414934618UL);
    told("gadget");
    TblSetItemFont(table, 3, 1, 7);
    told("font");
    FrmSetGadgetData(form, at(2003), (void *) 2055309303UL);
    told("gadget");
    bounds(24, 31, 79, 60);
    told("bounds");
    bounds(23, 37, 60, 55);
    told("bounds");
    InsPtEnable(1);
    told("caret");
    FldReleaseFocus(object(2002));
    told("focus");
    caseless(148);
    told("caseless");
    mask(~(keyBitHard1 | keyBitPageUp));
    told("mask");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 2);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 2);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 2);
    told("scrollers");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 0);
    told("scrollers");
    bounds(6, 27, 86, 11);
    told("bounds");
    FrmEraseForm(form);
    told("draw");
    InsPtSetHeight(0);
    told("height");
    FrmSetFocus(form, at(2002));
    told("focus");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 0);
    told("scrollers");
    FrmSetFocus(form, noFocus);
    told("focus");
    FrmActiveState(&kept[0], false);
    told("state");
    FldReleaseFocus(object(2002));
    told("focus");
    FldInsert(object(2002), "W", 1);
    told("text");
    FrmHideObject(form, at(2001));
    told("usable");
    bounds(30, 38, 114, 0);
    told("bounds");
    InsPtSetHeight(12);
    told("height");
    InsPtSetLocation(21, 128);
    told("place");
    FrmSetGadgetData(form, at(2003), (void *) 1177314260UL);
    told("gadget");
    bounds(28, 27, 44, 60);
    told("bounds");
    FrmUpdateScrollers(form, at(2005), at(2004), 3, 1);
    told("scrollers");
    mask(~0UL);
    told("mask");
    InsPtSetHeight(0);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    mask(~(keyBitHard1 | keyBitPageUp));
    told("mask");
    caseless(38);
    told("caseless");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 0);
    told("scrollers");
    CtlSetEnabled(object(2004), 0);
    told("enabled");
    InsPtSetHeight(24);
    told("height");
    FrmActiveState(&kept[0], true);
    told("state");
    FldInsert(object(2002), "gypsy quay ", 1);
    told("text");
    InsPtSetHeight(24);
    told("height");
    FrmActiveState(&kept[1], true);
    told("state");
    InsPtSetHeight(24);
    told("height");
    bounds(25, 32, 110, 60);
    told("bounds");
    FrmUpdateScrollers(form, at(2005), at(2004), 3, 1);
    told("scrollers");
    FrmSetGadgetData(form, at(2003), (void *) 641710925UL);
    told("gadget");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 3);
    told("scrollers");
    InsPtSetLocation(15, 138);
    told("place");
    FrmShowObject(form, at(2003));
    told("usable");
    FldInsert(object(2002), "a", 1);
    told("text");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 3);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    FrmShowObject(form, at(2002));
    told("usable");
    FrmActiveState(&kept[1], false);
    told("state");
    TblSetItemFont(table, 4, 0, 2);
    told("font");
    InsPtSetLocation(57, 7);
    told("place");
    InsPtSetLocation(111, 13);
    told("place");
    InsPtSetLocation(7, 2);
    told("place");
    InsPtSetHeight(21);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 3);
    told("scrollers");
    FrmActiveState(&kept[0], true);
    told("state");
    FrmUpdateScrollers(form, at(2005), at(2004), 1, 1);
    told("scrollers");
    FrmEraseForm(form);
    told("draw");
    TblHasScrollBar(table, 1);
    told("bar");
    FrmSetGadgetData(form, at(2003), (void *) 1284439056UL);
    told("gadget");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    FrmActiveState(&kept[0], true);
    told("state");
    FrmUpdateScrollers(form, at(2005), at(2004), 0, 0);
    told("scrollers");
    bounds(13, 36, 89, 11);
    told("bounds");
    bounds(21, 29, 72, 20);
    told("bounds");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 3);
    told("scrollers");
    InsPtSetLocation(1, 78);
    told("place");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    FrmActiveState(&kept[0], true);
    told("state");
    InsPtEnable(0);
    told("caret");
    FrmUpdateScrollers(form, at(2005), at(2004), 2, 0);
    told("scrollers");
    InsPtSetLocation(151, 99);
    told("place");
    FrmSetGadgetData(form, at(2003), (void *) 1123432216UL);
    told("gadget");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 2);
    told("scrollers");
    probeEnd();
    return 0;
}
