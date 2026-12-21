/*
 * FrmGetObjectBounds and FrmSetObjectBounds of a form's bitmap and its
 * gadget: the form, objbounds.rcp, made but not drawn; each object's
 * type and bounds read; the bitmap's and the gadget's bounds set to
 * 5,6 7 by 8, then read again, by FrmGetObjectBounds and
 * FrmGetObjectPosition.
 */

#include "probe.h"

static void bounds(FormType *form, const Char *when, UInt16 i)
{
    RectangleType r;
    Coord x, y;
    Char args[24], *p;

    FrmGetObjectBounds(form, i, &r);
    StrCopy(args, when);
    StrCat(args, " ");
    probeNumber(args + StrLen(args), i);
    p = probeNumber(probeResult, FrmGetObjectType(form, i));
    *p++ = ' ';
    p = probeNumber(p, r.topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, r.topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, r.extent.x);
    *p++ = ' ';
    p = probeNumber(p, r.extent.y);
    FrmGetObjectPosition(form, i, &x, &y);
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
    FormObjectKind kind;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    form = FrmInitForm(1000);
    n = FrmGetNumberOfObjects(form);
    for (i = 0; i < n; i++) {
        kind = FrmGetObjectType(form, i);
        if (kind == frmTitleObj)
            continue;
        bounds(form, "before", i);
    }
    RctSetRectangle(&r, 5, 6, 7, 8);
    for (i = 0; i < n; i++) {
        kind = FrmGetObjectType(form, i);
        if (kind != frmBitmapObj && kind != frmGadgetObj)
            continue;
        FrmSetObjectBounds(form, i, &r);
        bounds(form, "set", i);
    }
    FrmDeleteForm(form);

    probeEnd();
    return 0;
}
