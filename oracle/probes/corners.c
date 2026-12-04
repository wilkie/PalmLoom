/*
 * The shapes of rounded corners and frames, read back from the display.
 *
 * Each record is a corner of one shape, alone on the screen: a square of
 * 28 by 28 pixels as hex, four bytes a row, rows between slashes. The
 * shape is a rectangle at (30, 30), 60 by 60; the top-left square begins
 * at (26, 26) and the bottom-right at (68, 68), so that what a frame draws
 * outside the rectangle is in them.
 *
 * * `fill`: WinDrawRectangle with each corner diameter from 0 to 38.
 * * `inset`: the same on a rectangle of 100 by 100 at (0, 0): how far in
 *   each row of the top-left corner begins, rows in commas, to the first
 *   row that is not in.
 * * `band`: a rectangle 20 wide and of each height from 1 to 16, with a
 *   corner diameter of 7, and its widths, 20 by 6, 6 by 20, 13 by 12 and
 *   12 by 13: which rows are drawn, as their insets.
 * * `small`: squares of 1 to 16 with a corner diameter of 7, whole.
 * * `frame`: WinDrawRectangleFrame of frames made of their bits: corner
 *   diameter, width, shadow.
 * * `gray frame`: WinDrawGrayRectangleFrame.
 * * `outer`: a frame of width 1 and each corner diameter from 0 to 40,
 *   about a rectangle of 100 by 100 at (5, 5): how far in from x 4 each
 *   row from y 4 begins, as `inset`.
 * * `whole`: a frame about a rectangle of 16 by 12 at (8, 8), all of it:
 *   32 by 28 pixels from (0, 0).
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"

static UInt8 *screen;
static Int16 rowBytes;

static Boolean pixel(Int16 x, Int16 y)
{
    return (screen[y * rowBytes + x / 8] >> (7 - x % 8)) & 1;
}

/* A square of the screen, as hex rows between slashes. */
static void square(const Char *function, const Char *args, Int16 x0, Int16 y0, Int16 size)
{
    static const Char digits[] = "0123456789ABCDEF";
    Char *p = probeResult;
    Int16 x, y;

    for (y = y0; y < y0 + size; y++) {
        UInt32 bits = 0;

        if (y > y0)
            *p++ = '/';
        for (x = 0; x < 32; x++)
            bits = (bits << 1) | (x < size && pixel(x0 + x, y));
        for (x = 0; x < 8; x++)
            *p++ = digits[(bits >> (28 - 4 * x)) & 15];
    }
    *p = 0;
    probe(function, args, probeResult);
}

static void corners(const Char *function, const Char *args)
{
    Char name[40];

    StrCopy(name, args);
    StrCat(name, ", top left");
    square(function, name, 26, 26, 28);
    StrCopy(name, args);
    StrCat(name, ", bottom right");
    square(function, name, 68, 68, 28);
}

static void box(RectangleType *r, Coord x, Coord y, Coord w, Coord h)
{
    r->topLeft.x = x;
    r->topLeft.y = y;
    r->extent.x = w;
    r->extent.y = h;
}

static Char *num(Char *p, Int32 value)
{
    return probeNumber(p, value);
}

static void frame(UInt16 corner, UInt16 width, UInt16 shadow, Boolean gray)
{
    RectangleType r;
    FrameBitsType bits;
    Char args[32];
    Char *p;

    bits.word = 0;
    bits.bits.cornerDiam = corner;
    bits.bits.width = width;
    bits.bits.shadowWidth = shadow;
    WinEraseWindow();
    box(&r, 30, 30, 60, 60);
    if (gray)
        WinDrawGrayRectangleFrame(bits.word, &r);
    else
        WinDrawRectangleFrame(bits.word, &r);
    p = args;
    StrCopy(p, "corner ");
    p = num(p + StrLen(p), corner);
    StrCopy(p, " width ");
    p = num(p + StrLen(p), width);
    StrCopy(p, " shadow ");
    num(p + StrLen(p), shadow);
    corners(gray ? "gray frame" : "frame", args);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WindowType *w;
    RectangleType r;
    UInt16 d, s, c, width, shadow;
    Char args[16];
    FrameBitsType bits;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    w = (WindowType *)WinGetDisplayWindow();
    screen = (UInt8 *)w->displayAddrV20;
    rowBytes = (Int16)((w->displayWidthV20 + 7) / 8);

    probeNote("frame words");
    bits.word = 0;
    bits.bits.cornerDiam = 7;
    probeNumber(probeResult, bits.word);
    probe("frame word", "corner 7", probeResult);
    bits.word = 0;
    bits.bits.width = 2;
    bits.bits.shadowWidth = 1;
    probeNumber(probeResult, bits.word);
    probe("frame word", "width 2 shadow 1", probeResult);

    probeNote("fill");
    for (d = 0; d <= 38; d++) {
        WinEraseWindow();
        box(&r, 30, 30, 60, 60);
        WinDrawRectangle(&r, d);
        num(args, d);
        corners("fill", args);
    }

    probeNote("inset");
    for (d = 0; d <= 40; d++) {
        Char *p = probeResult;
        Int16 y;

        WinEraseWindow();
        box(&r, 0, 0, 100, 100);
        WinDrawRectangle(&r, d);
        for (y = 0; y < 50; y++) {
            Int16 x = 0;

            while (x < 50 && !pixel(x, y))
                x++;
            if (y > 0)
                *p++ = ',';
            p = num(p, x);
            if (x == 0)
                break;
        }
        num(args, d);
        probe("inset", args, probeResult);
    }

    probeNote("band");
    {
        static const Int16 sizes[][2] = {
            {20, 1}, {20, 2}, {20, 3}, {20, 4}, {20, 5}, {20, 6}, {20, 7}, {20, 8},
            {20, 9}, {20, 12}, {20, 13}, {20, 16}, {6, 20}, {13, 12}, {12, 13}, {12, 12}, {13, 13}};
        Int16 k;

        for (k = 0; k < (Int16)(sizeof sizes / sizeof sizes[0]); k++) {
            Char *p = probeResult;
            Int16 y;

            WinEraseWindow();
            box(&r, 10, 10, sizes[k][0], sizes[k][1]);
            WinDrawRectangle(&r, 7);
            for (y = 10; y < 10 + sizes[k][1]; y++) {
                Int16 x = 10, end;

                while (x < 10 + sizes[k][0] && !pixel(x, y))
                    x++;
                end = x;
                while (end < 10 + sizes[k][0] && pixel(end, y))
                    end++;
                if (y > 10)
                    *p++ = ',';
                p = num(p, x - 10);
                *p++ = '-';
                p = num(p, end - 10);
            }
            *p = 0;
            p = num(args, sizes[k][0]);
            *p++ = 'x';
            num(p, sizes[k][1]);
            probe("band", args, probeResult);
        }
    }

    probeNote("small");
    for (s = 1; s <= 16; s++) {
        WinEraseWindow();
        box(&r, 30, 30, s, s);
        WinDrawRectangle(&r, 7);
        num(args, s);
        square("small", args, 30, 30, 16);
    }

    probeNote("frame");
    for (c = 0; c <= 12; c++)
        for (width = 1; width <= 3; width++)
            frame(c, width, 0, false);
    for (shadow = 1; shadow <= 3; shadow++) {
        frame(0, 1, shadow, false);
        frame(2, 1, shadow, false);
        frame(3, 2, shadow, false);
        frame(7, 1, shadow, false);
    }
    frame(0, 0, 0, false);
    frame(7, 0, 1, false);

    probeNote("gray frame");
    frame(0, 1, 0, true);
    frame(4, 1, 0, true);
    frame(7, 2, 0, true);
    frame(2, 1, 1, true);

    probeNote("outer");
    for (d = 0; d <= 40; d++) {
        Char *p = probeResult;
        Int16 y;

        WinEraseWindow();
        box(&r, 5, 5, 100, 100);
        bits.word = 0;
        bits.bits.cornerDiam = d;
        bits.bits.width = 1;
        WinDrawRectangleFrame(bits.word, &r);
        for (y = 4; y < 54; y++) {
            Int16 x = 4;

            while (x < 54 && !pixel(x, y))
                x++;
            if (y > 4)
                *p++ = ',';
            p = num(p, x - 4);
            if (x == 4)
                break;
        }
        num(args, d);
        probe("outer", args, probeResult);
    }

    probeNote("whole");
    {
        static const UInt8 frames[][4] = {
            {0, 1, 1, 0}, {0, 1, 3, 0}, {0, 0, 1, 0}, {0, 2, 1, 0}, {0, 3, 2, 0},
            {3, 1, 1, 0}, {3, 2, 2, 0}, {7, 1, 1, 0}, {7, 0, 2, 0}, {5, 2, 1, 0},
            {7, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 1, 1}, {3, 2, 3, 1}, {7, 1, 0, 2}};
        Int16 k;

        for (k = 0; k < (Int16)(sizeof frames / sizeof frames[0]); k++) {
            Char *p;

            WinEraseWindow();
            box(&r, 8, 8, 16, 12);
            bits.word = 0;
            bits.bits.cornerDiam = frames[k][0];
            bits.bits.width = frames[k][1];
            bits.bits.shadowWidth = frames[k][2];
            bits.bits.threeD = frames[k][3] == 1;
            if (frames[k][3] == 2)
                WinDrawGrayRectangleFrame(bits.word, &r);
            else
                WinDrawRectangleFrame(bits.word, &r);
            p = args;
            p = num(p, frames[k][0]);
            *p++ = ' ';
            p = num(p, frames[k][1]);
            *p++ = ' ';
            p = num(p, frames[k][2]);
            *p++ = ' ';
            num(p, frames[k][3]);
            square("whole", args, 0, 0, 28);
        }
    }

    WinEraseWindow();
    probeEnd();
    return 0;
}
