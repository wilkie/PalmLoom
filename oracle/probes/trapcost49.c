/*
 * As trapcost, of WinDrawBitmap of bitmaps compressed by rows: five widths
 * at the sixteen columns of a word of the display, and three heights at two
 * of them; a row's bytes all as the row's above, every one different, and
 * half of them.
 */

#include "probe.h"

#define TIMES 200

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

/* The bits packed: a flag byte for each eight bytes of a row, then those
   which differ from the row above; the first row's all do. */
static void drawn(BitmapType *b, Int16 width, Int16 height, Coord x, UInt8 flags)
{
    Char name[40];
    UInt8 *to = (UInt8 *)(b + 1) + 2;
    Int16 i, row, byte, bytes = (width + 15) / 16 * 2;

    MemSet(b, sizeof(BitmapType), 0);
    b->width = width;
    b->height = height;
    b->rowBytes = bytes;
    *(UInt16 *)&b->flags = 0x8000;
    for (row = 0; row < height; row++)
        for (byte = 0; byte < bytes; byte++) {
            UInt8 now = row ? flags : 0xFF;

            if (byte % 8 == 0)
                *to++ = bytes - byte < 8 ? now & (0xFF << (8 - (bytes - byte))) : now;
            if (now & (0x80 >> (byte % 8)))
                *to++ = row % 2 ? 0x5A : 0xA5;
        }
    *(UInt16 *)(b + 1) = to - (UInt8 *)(b + 1);
    StrPrintF(name, "%d by %d at %d, %x", width, height, x, flags);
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
    b = MemPtrNew(sizeof(BitmapType) + 1200);
    MemSet(b, sizeof(BitmapType) + 1200, 0x5A);
    for (w = 0; w < (Int16)(sizeof(widths) / sizeof(widths[0])); w++)
        for (x = 16; x < 32; x++)
            drawn(b, widths[w], 26, x, 0xFF);
    for (w = 0; w < (Int16)(sizeof(heights) / sizeof(heights[0])); w++) {
        drawn(b, 24, heights[w], 19, 0);
        drawn(b, 24, heights[w], 29, 0xAA);
    }
    probeEnd();
    return 0;
}
