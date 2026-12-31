/*
 * Rounded corners erased and drawn in a window off the screen, and what is
 * copied of them to the display. Tiny Life erases its window so, just made:
 * the pixels a corner spares are then whatever the memory held, a block of
 * ones freed before it read back as ones, and no record is made of that.
 *
 * Each record is the four corners of a rectangle of 160 by 143 at (0, 0),
 * eight by eight pixels each, as hex, a byte a row: top left, top right,
 * bottom left, bottom right; the last row of a bottom corner the
 * rectangle's own.
 *
 * * `off`: erased, or drawn, with each corner diameter over all black or
 *   all white, read from the window's bits.
 * * `copied`: that copied to the display, all white or black before.
 * * `display`: the same erased or drawn on the display itself.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"

static Char *corner(Char *p, UInt8 *bits, Int16 rowBytes, Int16 x, Int16 y)
{
    static const Char digits[] = "0123456789ABCDEF";
    Int16 row;

    for (row = 0; row < 8; row++) {
        UInt8 byte = bits[(y + row) * rowBytes + x / 8];

        *p++ = digits[byte >> 4];
        *p++ = digits[byte & 15];
    }
    return p;
}

static void four(const Char *function, const Char *args, WinHandle window)
{
    WindowType *w = (WindowType *)window;
    UInt8 *bits = (UInt8 *)w->displayAddrV20;
    Int16 rowBytes = 20;
    Char *p = probeResult;

    p = corner(p, bits, rowBytes, 0, 0);
    *p++ = '/';
    p = corner(p, bits, rowBytes, 152, 0);
    *p++ = '/';
    p = corner(p, bits, rowBytes, 0, 135);
    *p++ = '/';
    p = corner(p, bits, rowBytes, 152, 135);
    *p = 0;
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt8 diameters[] = {0, 1, 2, 3, 4, 5, 8, 12};
    WinHandle display, off;
    RectangleType r;
    UInt16 error, i, black, draw;
    Char args[32];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    display = WinGetDisplayWindow();
    r.topLeft.x = r.topLeft.y = 0;
    r.extent.x = 160;
    r.extent.y = 143;
    off = WinCreateOffscreenWindow(160, 143, screenFormat, &error);
    for (i = 0; i < sizeof diameters; i++)
        for (black = 0; black < 2; black++)
            for (draw = 0; draw < 2; draw++) {
                StrCopy(args, draw ? "draw " : "erase ");
                probeNumber(args + StrLen(args), diameters[i]);
                StrCat(args, black ? " over black" : " over white");
                WinSetDrawWindow(off);
                if (black)
                    WinDrawRectangle(&r, 0);
                else
                    WinEraseRectangle(&r, 0);
                if (draw)
                    WinDrawRectangle(&r, diameters[i]);
                else
                    WinEraseRectangle(&r, diameters[i]);
                four("off", args, off);
                WinSetDrawWindow(display);
                if (black)
                    WinEraseRectangle(&r, 0);
                else
                    WinDrawRectangle(&r, 0);
                WinCopyRectangle(off, display, &r, 0, 0, winPaint);
                four("copied", args, display);
                if (black)
                    WinDrawRectangle(&r, 0);
                else
                    WinEraseRectangle(&r, 0);
                if (draw)
                    WinDrawRectangle(&r, diameters[i]);
                else
                    WinEraseRectangle(&r, diameters[i]);
                four("display", args, display);
            }
    WinSetDrawWindow(display);
    WinDeleteWindow(off, false);
    probeEnd();
    return 0;
}
