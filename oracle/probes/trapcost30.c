/*
 * As trapcost, of text erased, inverted and drawn white on black, 300 of
 * each, beside the same drawn: one character, five, ten and twenty, at a
 * byte's edge and three columns past it, in the large font, spaces, and
 * text the display shows none of; and WinFillRectangle, 200 of each, of
 * square and round corners, of three sizes, at a byte's edge and past it,
 * of black, of gray and of a pattern of dots.
 */

#include "probe.h"

static UInt32 before;

static void start(void)
{
    UInt32 now = TimGetTicks();

    while (TimGetTicks() == now)
        ;
    before = TimGetTicks();
}

static void report(const Char *function, const Char *name)
{
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe(function, name, probeResult);
}

static void chars(const Char *name, const Char *text, Int16 count, Coord x, Coord y)
{
    Int16 i;

    start();
    for (i = 0; i < 300; i++)
        WinDrawChars(text, count, x, y);
    report("WinDrawChars", name);
    start();
    for (i = 0; i < 300; i++)
        WinEraseChars(text, count, x, y);
    report("WinEraseChars", name);
    start();
    for (i = 0; i < 300; i++)
        WinInvertChars(text, count, x, y);
    report("WinInvertChars", name);
    start();
    for (i = 0; i < 300; i++)
        WinDrawInvertedChars(text, count, x, y);
    report("WinDrawInvertedChars", name);
}

static void fill(const Char *name, Coord x, Coord wide, Coord high, UInt16 corner, UInt8 even, UInt8 odd)
{
    RectangleType r;
    CustomPatternType pattern;
    Int16 i;

    for (i = 0; i < 8; i++)
        ((UInt8 *)&pattern)[i] = (i & 1) ? odd : even;
    WinSetPattern((void *)&pattern);
    RctSetRectangle(&r, x, 40, wide, high);
    start();
    for (i = 0; i < 200; i++)
        WinFillRectangle(&r, corner);
    report("WinFillRectangle", name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char letters[] = "aaaaaaaaaaaaaaaaaaaa";
    static const Char spaces[] = "                    ";

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    chars("1", letters, 1, 8, 20);
    chars("5", letters, 5, 8, 20);
    chars("10", letters, 10, 8, 20);
    chars("20", letters, 20, 8, 20);
    chars("10 at 11", letters, 10, 11, 20);
    chars("10 spaces", spaces, 10, 8, 20);
    chars("10 hidden", letters, 10, 8, 170);
    FntSetFont(largeFont);
    chars("10 large", letters, 10, 8, 20);
    FntSetFont(stdFont);
    fill("16 by 16", 8, 16, 16, 0, 0xFF, 0xFF);
    fill("16 by 64", 8, 16, 64, 0, 0xFF, 0xFF);
    fill("64 by 16", 8, 64, 16, 0, 0xFF, 0xFF);
    fill("64 by 16 at 11", 11, 64, 16, 0, 0xFF, 0xFF);
    fill("64 by 16, gray", 8, 64, 16, 0, 0xAA, 0x55);
    fill("64 by 16, dots", 8, 64, 16, 0, 0x88, 0x00);
    fill("16 by 16, corner 3", 8, 16, 16, 3, 0xFF, 0xFF);
    fill("16 by 64, corner 3", 8, 16, 64, 3, 0xFF, 0xFF);
    fill("64 by 16, corner 3", 8, 64, 16, 3, 0xFF, 0xFF);
    fill("64 by 16, corner 3, at 11", 11, 64, 16, 3, 0xFF, 0xFF);
    fill("64 by 16, corner 3, gray", 8, 64, 16, 3, 0xAA, 0x55);
    fill("64 by 32, corner 8", 8, 64, 32, 8, 0xFF, 0xFF);
    fill("64 by 32, corner 3", 8, 64, 32, 3, 0xFF, 0xFF);
    probeEnd();
    return 0;
}
