/*
 * What drawing in gray leaves as the pattern, got by WinGetPattern after
 * one of slopes is set: gray lines along a row, a column and a slope, gray
 * frames at even and odd corners, the same in a window at an odd corner,
 * gray text, a field, selector triggers and a whole form.
 */

#include "probe.h"

static FormType *form;

static void draw(UInt16 what)
{
    RectangleType r;

    RctSetRectangle(&r, 20 + (what & 1), 30, 20, 10);
    switch (what) {
    case 0:
        WinDrawGrayLine(10, 100, 40, 100);
        break;
    case 1:
        WinDrawGrayLine(10, 100, 10, 120);
        break;
    case 2:
        WinDrawGrayLine(10, 100, 30, 110);
        break;
    case 3:
    case 4:
        WinDrawGrayRectangleFrame(simpleFrame, &r);
        break;
    case 5:
        WinDrawRectangleFrame(simpleFrame, &r);
        break;
    case 6:
        WinSetUnderlineMode(grayUnderline);
        WinDrawChars("Words", 5, 10, 100);
        WinSetUnderlineMode(noUnderline);
        break;
    case 7:
        FldDrawField(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4061)));
        break;
    case 8:
    case 9:
    case 10:
        CtlDrawControl(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4054 + what)));
        break;
    case 11:
        WinFillRectangle(&r, 0);
        break;
    case 12:
        WinDrawGrayLine(10, 100, 10, 100);
        break;
    default:
        FrmDrawForm(form);
    }
}

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static const Char *const names[] = { "gray row", "gray column", "gray slope", "gray frame, odd", "gray frame, even",
        "frame", "gray text", "field", "selector, even", "selector, odd", "button", "fill", "gray point", "form" };
    CustomPatternType pattern = { 0x88, 0x44, 0x22, 0x11, 0x80, 0x40, 0x20, 0x10 }, left;
    WinHandle window, whole;
    RectangleType r;
    UInt16 what, where, error;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(4060);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    whole = WinGetDrawWindow();
    RctSetRectangle(&r, 31, 60, 80, 50);
    window = WinCreateWindow(&r, noFrame, false, false, &error);
    for (where = 0; where < 2; where++)
        for (what = 0; what < 14; what++) {
            WinSetDrawWindow(where ? window : whole);
            WinSetPattern((const CustomPatternType *)&pattern);
            draw(what);
            WinGetPattern(&left);
            probeHex(probeResult, (UInt8 *)&left, 8);
            probe("WinGetPattern", names[what], probeResult);
        }
    probeEnd();
    return 0;
}
