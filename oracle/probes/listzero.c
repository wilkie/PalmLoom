/*
 * Lists of nothing drawn, as LookAtMe's of no records: one made no rows
 * high by LstSetHeight(0), one of no items with three rows, one of no
 * items no rows high; the form drawn, then each list drawn again by
 * LstDrawList; and their bounds after.
 */

#include "probe.h"
#include "picture.h"

static void bounds(const Char *args, FormPtr form, UInt16 id)
{
    RectangleType r;

    FrmGetObjectBounds(form, FrmGetObjectIndex(form, id), &r);
    StrPrintF(probeResult, "%d %d %d %d", r.topLeft.x, r.topLeft.y, r.extent.x, r.extent.y);
    probe("bounds", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;
    ListPtr a, b, c;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    a = (ListPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2));
    b = (ListPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3));
    c = (ListPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4));
    LstSetHeight(a, 0);
    LstSetListChoices(b, 0, 0);
    LstSetListChoices(c, 0, 0);
    LstSetHeight(c, 0);
    FrmDrawForm(form);
    picture("drawn");
    LstDrawList(a);
    LstDrawList(b);
    LstDrawList(c);
    picture("drawn again");
    bounds("no rows", form, 2);
    bounds("no items", form, 3);
    bounds("neither", form, 4);
    probeEnd();
    return 0;
}
