/*
 * What WinSaveBits keeps of the screen: the bits' chunk's size and its
 * bytes, or their CRC, of a blank screen and one with a rectangle, lines
 * and gray in it, at several places and sizes; its bitmap's fields;
 * all of whole words across but one, as what a line's bits past the
 * width are is whatever the stack held.
 */

#include "probe.h"

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void save(const Char *what, Coord left, Coord top, Coord width, Coord height)
{
    static Char args[60];
    RectangleType r;
    UInt16 error;
    WinHandle window;
    UInt8 *bitmap, *bits;
    UInt32 size;
    Char *p = args;

    StrCopy(p, what);
    p += StrLen(what);
    *p++ = ' ';
    p = next(p, left);
    p = next(p, top);
    p = next(p, width);
    next(p, height);
    RctSetRectangle(&r, left, top, width, height);
    window = WinSaveBits(&r, &error);
    bitmap = *(UInt8 **)((UInt8 *)window + 26);
    bits = *(UInt8 **)bitmap;
    size = MemPtrSize(bits);
    p = next(probeResult, size);
    p = probeHex(p, bitmap + 4, 14);
    probe("bitmap", args, probeResult);
    probeHex(probeResult, bits, size < 200 ? size : 200);
    probe("bits", args, probeResult);
    WinRestoreBits(window, left, top);
}

static void all(const Char *what)
{
    save(what, 10, 10, 32, 30);
    save(what, 0, 0, 16, 4);
    save(what, 0, 0, 16, 40);
    save(what, 0, 0, 32, 30);
    save(what, 16, 16, 64, 20);
    save(what, 16, 16, 80, 20);
    save(what, 3, 5, 96, 25);
    save(what, 20, 60, 2, 11);
    save(what, 0, 0, 160, 20);
    save(what, 125, 140, 32, 20);
}

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    RectangleType r;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    WinEraseWindow();
    all("blank");
    RctSetRectangle(&r, 14, 12, 50, 9);
    WinDrawRectangle(&r, 3);
    WinDrawLine(0, 0, 100, 60);
    WinDrawGrayLine(5, 30, 159, 18);
    WinDrawChars("Saved bits", 10, 20, 62);
    all("drawn");
    probeEnd();
    return 0;
}
