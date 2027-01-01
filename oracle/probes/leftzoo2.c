/*
 * Calls of the form's arrows, a gadget's data, the insertion point's
 * height, a table's scroll bar, bounds and fonts, the keys' mask and the
 * active state, in a pseudo-random order, seed 2: 90 of them. After each,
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
    caseless(128);
    told("caseless");
    FrmActiveState(&kept[0], true);
    told("state");
    TblHasScrollBar(table, 3);
    told("bar");
    TblSetItemFont(table, 4, 1, 2);
    told("font");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    InsPtEnable(1);
    told("caret");
    CtlSetEnabled(object(2004), 0);
    told("enabled");
    FrmShowObject(form, at(2002));
    told("usable");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    TblSetItemFont(table, 3, 1, 2);
    told("font");
    FrmActiveState(&kept[1], false);
    told("state");
    CtlSetEnabled(object(2005), 1);
    told("enabled");
    FldReleaseFocus(object(2002));
    told("focus");
    FrmSetGadgetData(form, at(2003), (void *) 1520092894UL);
    told("gadget");
    TblRedrawTable(table);
    told("draw");
    InsPtSetLocation(124, 56);
    told("place");
    InsPtSetHeight(40);
    told("height");
    FrmSetGadgetData(form, at(2003), (void *) 1329563511UL);
    told("gadget");
    InsPtSetHeight(12);
    told("height");
    caseless(250);
    told("caseless");
    TblSetItemFont(table, 4, 0, 2);
    told("font");
    caseless(97);
    told("caseless");
    caseless(30);
    told("caseless");
    FrmActiveState(&kept[1], true);
    told("state");
    FrmEraseForm(form);
    told("draw");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    TblHasScrollBar(table, 0);
    told("bar");
    InsPtSetLocation(44, 63);
    told("place");
    TblDrawTable(table);
    told("draw");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 3);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    caseless(0);
    told("caseless");
    InsPtEnable(0);
    told("caret");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 2);
    told("scrollers");
    FldGrabFocus(object(2002));
    told("focus");
    InsPtSetHeight(0);
    told("height");
    InsPtSetHeight(24);
    told("height");
    FrmActiveState(&kept[1], false);
    told("state");
    FrmActiveState(&kept[1], true);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 2);
    told("scrollers");
    TblHasScrollBar(table, 3);
    told("bar");
    mask(0);
    told("mask");
    FrmSetGadgetData(form, at(2003), (void *) 565655455UL);
    told("gadget");
    CtlSetEnabled(object(2004), 0);
    told("enabled");
    bounds(32, 38, 44, 11);
    told("bounds");
    FrmShowObject(form, at(2002));
    told("usable");
    FrmUpdateScrollers(form, at(2005), at(2004), 2, 3);
    told("scrollers");
    InsPtSetLocation(108, 71);
    told("place");
    TblSetItemFont(table, 1, 0, 7);
    told("font");
    TblHasScrollBar(table, 0);
    told("bar");
    TblSetItemFont(table, 1, 0, 0);
    told("font");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 1);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 2);
    told("scrollers");
    FrmSetFocus(form, noFocus);
    told("focus");
    TblRedrawTable(table);
    told("draw");
    TblHasScrollBar(table, 2);
    told("bar");
    FrmActiveState(&kept[1], true);
    told("state");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 2);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 1);
    told("scrollers");
    InsPtSetHeight(30);
    told("height");
    TblHasScrollBar(table, 0);
    told("bar");
    InsPtSetHeight(30);
    told("height");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 3);
    told("scrollers");
    bounds(13, 34, 118, 0);
    told("bounds");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    caseless(112);
    told("caseless");
    bounds(7, 34, 87, 33);
    told("bounds");
    FldInsert(object(2002), "a", 1);
    told("text");
    InsPtEnable(1);
    told("caret");
    FrmUpdateScrollers(form, at(2004), at(2005), 2, 1);
    told("scrollers");
    FrmSetFocus(form, noFocus);
    told("focus");
    FldInsert(object(2002), "a", 1);
    told("text");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 0);
    told("scrollers");
    FrmUpdateScrollers(form, at(2004), at(2005), 0, 2);
    told("scrollers");
    bounds(31, 37, 77, 33);
    told("bounds");
    FrmHideObject(form, at(2003));
    told("usable");
    FrmSetGadgetData(form, at(2003), (void *) 362112541UL);
    told("gadget");
    FrmActiveState(&kept[0], false);
    told("state");
    CtlSetEnabled(object(2004), 1);
    told("enabled");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 1);
    told("scrollers");
    InsPtEnable(1);
    told("caret");
    TblRedrawTable(table);
    told("draw");
    CtlSetEnabled(object(2005), 0);
    told("enabled");
    FrmUpdateScrollers(form, at(2004), at(2005), 1, 2);
    told("scrollers");
    FrmShowObject(form, at(2005));
    told("usable");
    bounds(25, 27, 113, 60);
    told("bounds");
    FrmUpdateScrollers(form, at(2004), at(2005), 3, 0);
    told("scrollers");
    FrmActiveState(&kept[0], false);
    told("state");
    probeEnd();
    return 0;
}
