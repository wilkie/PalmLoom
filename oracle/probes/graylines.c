/*
 * WinDrawGrayLine's dots: which of a line's pixels are black, for columns
 * at even and odd x, drawn down and up from even and odd rows, and rows at
 * even and odd y from even and odd columns, read from the display's
 * memory: a 1 for each black pixel along the line, from its top or left.
 */

#include "probe.h"

static UInt8 *screen;
static Int16 rowBytes;

static Boolean black(Int16 x, Int16 y)
{
    return (screen[y * rowBytes + x / 8] & (0x80 >> (x % 8))) != 0;
}

static void line(const Char *name, Int16 x1, Int16 y1, Int16 x2, Int16 y2)
{
    Char text[64];
    Int16 n = 0, i, top = y1 < y2 ? y1 : y2, left = x1 < x2 ? x1 : x2;
    Int16 length = (x1 == x2 ? (y1 > y2 ? y1 - y2 : y2 - y1) : (x1 > x2 ? x1 - x2 : x2 - x1)) + 1;

    WinEraseWindow();
    WinDrawGrayLine(x1, y1, x2, y2);
    for (i = 0; i < length && n < 60; i++)
        text[n++] = (x1 == x2 ? black(x1, top + i) : black(left + i, y1)) ? '1' : '0';
    text[n] = 0;
    probe("dots", name, text);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WindowType *w;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    w = (WindowType *)WinGetDisplayWindow();
    screen = (UInt8 *)w->displayAddrV20;
    rowBytes = (Int16)((w->displayWidthV20 + 7) / 8);
    line("column x 2, rows 10 to 17", 2, 10, 2, 17);
    line("column x 3, rows 10 to 17", 3, 10, 3, 17);
    line("column x 3, rows 11 to 18", 3, 11, 3, 18);
    line("column x 4, rows 11 to 18", 4, 11, 4, 18);
    line("column x 3, rows 17 up to 10", 3, 17, 3, 10);
    line("column x 159, rows 0 to 7", 159, 0, 159, 7);
    line("column x 159, rows 159 up to 150", 159, 159, 159, 150);
    line("row y 3, columns 10 to 17", 10, 3, 17, 3);
    line("row y 3, columns 11 to 18", 11, 3, 18, 3);
    line("row y 4, columns 11 to 18", 11, 4, 18, 4);
    line("row y 3, columns 17 back to 10", 17, 3, 10, 3);
    probeEnd();
    return 0;
}
