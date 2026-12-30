/*
 * Text across the edges of the clip, further than textedge: "WiMl" slid a
 * pixel at a time over each edge of a clip of 20,30 100 by 50, four places
 * a picture, so that each character in turn shows one column or row, in
 * the standard, bold and large fonts, drawn and inverted; then in clips
 * one, two and three columns wide or rows high, the text over them and
 * with its first or last column or row in them.
 */

#include "probe.h"
#include "picture.h"

static const Char text[] = "WiMl";
static Int16 wide, tall;

static void put(Int16 x, Int16 y, Boolean inverted)
{
    if (inverted)
        WinDrawInvertedChars(text, 4, x, y);
    else
        WinDrawChars(text, 4, x, y);
}

static void name(Char *to, const Char *side, Int16 a, Int16 b)
{
    StrCopy(to, side);
    StrCat(to, " ");
    probeNumber(to + StrLen(to), a);
    StrCat(to, " ");
    probeNumber(to + StrLen(to), b);
}

static void slide(FontID font)
{
    Char called[40];
    Int16 i, k;

    FntSetFont(font);
    wide = FntCharsWidth(text, 4);
    tall = FntLineHeight();
    for (i = 0; i < wide; i += 6) {
        WinEraseWindow();
        for (k = 0; k < 6; k++) {
            /* Left and right of one row each, half of them inverted. */
            put(20 - wide + i + k, 30 + k * 8, k & 1);
            put(119 - i - k, 30 + k * 8, k & 1);
        }
        name(called, "across", font, i);
        picture(called);
    }
    WinEraseWindow();
    for (k = 0; k < 4; k++) {
        put(20 + k * 25, 30 - tall + k, k & 1);
        put(20 + k * 25, 80 - k, k & 1);
    }
    name(called, "down", font, 0);
    picture(called);
}

static void narrow(Int16 size)
{
    RectangleType clip;
    Char called[40];
    Int16 i;

    WinResetClip();
    WinEraseWindow();
    /* The text over the clip; its last column in it; its first. */
    for (i = 0; i < 6; i++) {
        RctSetRectangle(&clip, 60, 20 + i * 20, size, 16);
        WinSetClip(&clip);
        put(i < 2 ? 50 : i < 4 ? 61 - wide : 60 + size - 1, 22 + i * 20, i & 1);
        WinResetClip();
    }
    name(called, "columns", size, 0);
    picture(called);
    WinEraseWindow();
    for (i = 0; i < 6; i++) {
        RctSetRectangle(&clip, 2 + i * 26, 60, 26, size);
        WinSetClip(&clip);
        put(2 + i * 26, i < 2 ? 55 : i < 4 ? 61 - tall : 60 + size - 1, i & 1);
        WinResetClip();
    }
    name(called, "rows", size, 0);
    picture(called);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    RectangleType clip;
    Int16 size;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    pictureOpen();
    RctSetRectangle(&clip, 20, 30, 100, 50);
    WinSetClip(&clip);
    slide(stdFont);
    slide(boldFont);
    slide(largeFont);
    FntSetFont(stdFont);
    wide = FntCharsWidth(text, 4);
    tall = FntLineHeight();
    for (size = 1; size <= 3; size++)
        narrow(size);
    probeEnd();
    return 0;
}
