/*
 * FrmGetObjectBounds, FrmGetObjectPosition, FrmSetObjectBounds and
 * FrmSetObjectPosition of one of each type of a form's objects,
 * objedges.rcp, not drawn: as it came, its bounds set to 5,6 7 by 8, and
 * its position to 21,22. Before each reading the answers are filled with
 * -99, so what is not written shows. Then the same of a second form's
 * title, once the form is drawn.
 */

#include "probe.h"

static void bounds(FormType *form, const Char *when, UInt16 i)
{
    RectangleType r;
    Coord x = -99, y = -99;
    Char args[24], *p;

    RctSetRectangle(&r, -99, -99, -99, -99);
    FrmGetObjectBounds(form, i, &r);
    FrmGetObjectPosition(form, i, &x, &y);
    StrCopy(args, when);
    StrCat(args, " ");
    probeNumber(args + StrLen(args), FrmGetObjectType(form, i));
    p = probeNumber(probeResult, r.topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, r.topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, r.extent.x);
    *p++ = ' ';
    p = probeNumber(p, r.extent.y);
    *p++ = ' ';
    *p++ = 'a';
    *p++ = 't';
    *p++ = ' ';
    p = probeNumber(p, x);
    *p++ = ' ';
    probeNumber(p, y);
    probe("bounds", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    RectangleType r;
    UInt16 i, n;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(1000);
    n = FrmGetNumberOfObjects(form);
    for (i = 0; i < n; i++) {
        bounds(form, "came", i);
        RctSetRectangle(&r, 5, 6, 7, 8);
        FrmSetObjectBounds(form, i, &r);
        bounds(form, "bounds set", i);
        FrmSetObjectPosition(form, i, 21, 22);
        bounds(form, "position set", i);
    }
    FrmDeleteForm(form);
    form = FrmInitForm(1100);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    bounds(form, "drawn", 0);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
