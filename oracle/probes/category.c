/*
 * A category trigger's label, set as Memo Pad sets it: CategoryGetName of
 * all categories, and CategorySetTriggerLabel of names short and long --
 * what the name becomes, the trigger's bounds after, and the screen -- and
 * CtlSetLabel on a popup trigger, anchored at its right and at its left,
 * to compare.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static ControlType *control(UInt16 id)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void bounds(const Char *name, UInt16 id)
{
    RectangleType r;
    FormType *form = FrmGetActiveForm();
    Char *p;

    FrmGetObjectBounds(form, FrmGetObjectIndex(form, id), &r);
    p = probeNumber(probeResult, r.topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, r.topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, r.extent.x);
    *p++ = ' ';
    probeNumber(p, r.extent.y);
    probe("bounds", name, probeResult);
}

/* Static, as the label is kept by pointer. */
static Char names[6][40];

static void setTrigger(UInt16 which, const Char *name, Boolean category)
{
    Char *kept = names[which];
    Char args[48];

    StrCopy(kept, name);
    StrCopy(args, category ? "category " : "label ");
    StrCat(args, name);
    if (category)
        CategorySetTriggerLabel(control(1701), kept);
    else
        CtlSetLabel(control(which == 5 ? 1703 : 1701), kept);
    probe("name", args, kept);
    number("same", args, CtlGetLabel(control(which == 5 ? 1703 : 1701)) == kept);
    bounds(args, which == 5 ? 1703 : 1701);
    picture(args);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    DmOpenRef db;
    Char name[dmCategoryLength + 8];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("names");
    db = DmOpenDatabaseByTypeCreator('DATA', 'memo', dmModeReadOnly);
    MemSet(name, sizeof name, 0xAA);
    CategoryGetName(db, dmAllCategories, name);
    probeHex(probeResult, (const UInt8 *)name, 8);
    probe("name", "all", probeResult);
    DmCloseDatabase(db);

    probeNote("form");
    form = FrmInitForm(1700);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    bounds("drawn", 1701);
    bounds("drawn", 1703);
    picture("drawn");

    probeNote("labels");
    setTrigger(0, "All", true);
    setTrigger(1, "Business", true);
    setTrigger(2, "Unfiled", true);
    setTrigger(3, "A rather long category", true);
    setTrigger(4, "Personal and private", false);
    setTrigger(5, "Left and long enough", false);

    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
