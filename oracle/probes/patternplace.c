/*
 * A pattern of slopes filled in a rectangle, a round one and a line, gray
 * frames and lines, and text drawn, erased and inverted with a gray and a
 * solid underline: each at four places, a column and a row apart, in the
 * form's window, in one at an odd column and row and in one off the
 * screen, copied; text half on black, too; and the screen by hash after each
 * (picture.h).
 */

#include "probe.h"
#include "picture.h"

static void draw(UInt16 what, Coord x, Coord y)
{
    RectangleType r;

    RctSetRectangle(&r, x, y, 14, 9);
    switch (what) {
    case 0:
        WinFillRectangle(&r, 0);
        break;
    case 1:
        WinFillRectangle(&r, 4);
        break;
    case 2:
        WinFillLine(x, y, x + 5, y + 16);
        break;
    case 3:
        WinFillLine(x, y, x + 14, y);
        break;
    case 4:
        WinDrawGrayRectangleFrame(simpleFrame, &r);
        break;
    case 5:
        WinDrawGrayLine(x, y, x + 5, y + 16);
        break;
    case 6:
        WinDrawGrayLine(x, y, x + 14, y);
        break;
    case 7:
        WinDrawGrayLine(x, y, x, y + 14);
        break;
    case 14:
    case 15:
    case 16:
        RctSetRectangle(&r, x + 3, y, 11, 14);
        WinDrawRectangle(&r, 0);
        WinSetUnderlineMode(grayUnderline);
        if (what == 14)
            WinInvertChars("gy", 2, x, y);
        else if (what == 15)
            WinEraseChars("gy", 2, x, y);
        else
            WinDrawChars("gy", 2, x, y);
        WinSetUnderlineMode(noUnderline);
        break;
    default:
        WinSetUnderlineMode(what < 11 ? grayUnderline : solidUnderline);
        if (what == 8 || what == 11)
            WinDrawChars("ab", 2, x, y);
        else if (what == 9 || what == 12)
            WinEraseChars("ab", 2, x, y);
        else
            WinInvertChars("ab", 2, x, y);
        WinSetUnderlineMode(noUnderline);
    }
}

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static const Char *const names[] = { "rectangle", "round", "slope", "row", "gray frame", "gray slope", "gray row",
        "gray column", "gray drawn", "gray erased", "gray inverted", "solid drawn", "solid erased", "solid inverted",
        "inverted on black", "erased on black", "drawn on black" };
    static const Char *const places[] = { " form", " window", " off" };
    CustomPatternType pattern = { 0x88, 0x44, 0x22, 0x11, 0x80, 0x40, 0x20, 0x10 };
    FormType *form;
    WinHandle windows[3];
    RectangleType r, all;
    UInt16 what, where, at, error;
    Char name[40];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(4050);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    windows[0] = WinGetDrawWindow();
    RctSetRectangle(&r, 31, 61, 80, 50);
    windows[1] = WinCreateWindow(&r, noFrame, false, false, &error);
    windows[2] = WinCreateOffscreenWindow(80, 50, screenFormat, &error);
    RctSetRectangle(&all, 0, 0, 80, 50);
    for (what = 0; what < 17; what++) {
        for (where = 0; where < 3; where++) {
            WinSetDrawWindow(windows[0]);
            RctSetRectangle(&r, 0, 20, 160, 140);
            WinEraseRectangle(&r, 0);
            WinSetDrawWindow(windows[where]);
            if (where)
                WinEraseRectangle(&all, 0);
            WinSetPattern((const CustomPatternType *)&pattern);
            for (at = 0; at < 4; at++)
                draw(what, 2 + 18 * at + (at & 1), 22 + (at >> 1));
            if (where == 2)
                WinCopyRectangle(windows[2], windows[0], &all, 20, 50, winPaint);
            StrCopy(name, names[what]);
            StrCat(name, places[where]);
            picture(name);
        }
    }
    probeEnd();
    return 0;
}
