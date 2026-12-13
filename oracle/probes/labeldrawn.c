/*
 * FrmSetCategoryLabel on a form drawn, as the Address Book's record view
 * sets its category's label again on its frmUpdateEvent: the form in
 * labeldrawn.rcp drawn with its right label "Unfiled", then given
 * "Business", longer, "QA", shorter, and its other label "Elsewhere";
 * after each the label's bounds and the screen by its hash (picture.h);
 * then the form drawn again, pictured.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"
#include "picture.h"

static Char bounds[48];

static Char *field(Char *p, Int32 value)
{
    *p++ = ' ';
    return probeNumber(p, value);
}

static void label(FormType *form, UInt16 id, const Char *name)
{
    RectangleType r;
    Char *p;

    FrmGetObjectBounds(form, FrmGetObjectIndex(form, id), &r);
    p = probeNumber(bounds, r.topLeft.x);
    p = field(p, r.topLeft.y);
    p = field(p, r.extent.x);
    field(p, r.extent.y);
    probe("bounds", name, bounds);
    picture(name);
}

static Char business[] = "Business";
static Char qa[] = "QA";
static Char elsewhere[] = "Elsewhere";
static Char unfiled[] = "Unfiled";

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmSetCategoryLabel(form, FrmGetObjectIndex(form, 1001), unfiled);
    FrmDrawForm(form);
    label(form, 1001, "drawn");
    FrmSetCategoryLabel(form, FrmGetObjectIndex(form, 1001), business);
    label(form, 1001, "longer");
    FrmSetCategoryLabel(form, FrmGetObjectIndex(form, 1001), qa);
    label(form, 1001, "shorter");
    FrmSetCategoryLabel(form, FrmGetObjectIndex(form, 1002), elsewhere);
    label(form, 1002, "other");
    FrmDrawForm(form);
    label(form, 1001, "again");
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
