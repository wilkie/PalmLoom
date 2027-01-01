/*
 * As trapcost, of WinDrawBitmap uncompressed: five widths at the sixteen
 * columns of a word of the display, and three heights at two of them.
 */

#include "probe.h"

#define TIMES 250

static UInt32 before;

static void start(void)
{
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
}

static void report(const Char *name)
{
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

static void drawn(BitmapType *b, Int16 width, Int16 height, Coord x)
{
    Char name[40];
    Int16 i;

    MemSet(b, sizeof(BitmapType), 0);
    b->width = width;
    b->height = height;
    b->rowBytes = (width + 15) / 16 * 2;
    StrPrintF(name, "%d by %d at %d", width, height, x);
    start();
    for (i = 0; i < TIMES; i++)
        WinDrawBitmap(b, x, 8);
    report(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Int16 widths[] = { 12, 24, 32, 40, 64 };
    static const Int16 heights[] = { 1, 8, 60 };
    BitmapType *b;
    Int16 w, x;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    b = MemPtrNew(sizeof(BitmapType) + 600);
    MemSet(b, sizeof(BitmapType) + 600, 0x5A);
    for (w = 0; w < (Int16)(sizeof(widths) / sizeof(widths[0])); w++)
        for (x = 16; x < 32; x++)
            drawn(b, widths[w], 26, x);
    for (w = 0; w < (Int16)(sizeof(heights) / sizeof(heights[0])); w++) {
        drawn(b, 24, heights[w], 19);
        drawn(b, 24, heights[w], 29);
    }
    probeEnd();
    return 0;
}
