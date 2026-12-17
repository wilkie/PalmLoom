/*
 * As trapcost, of WinDrawBitmap of small bitmaps to the display, as PAC
 * draws its maze: 8 by 8 at columns 0, 8, 3, 68, 72, 75 and 76, at rows 0
 * and 68; 16 by 8 at 0 and 3; 8 by 16 at 0 and 3; each 1,000 times.
 */

#include "probe.h"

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

static void drawn(const Char *name, BitmapType *b, Coord x, Coord y)
{
    Int16 i;

    start();
    for (i = 0; i < 1000; i++)
        WinDrawBitmap(b, x, y);
    report(name);
}

static BitmapType *made(Int16 width, Int16 height)
{
    UInt16 rowBytes = ((width + 15) / 16) * 2;
    BitmapType *b = MemPtrNew(sizeof(BitmapType) + rowBytes * height);

    MemSet(b, sizeof(BitmapType) + rowBytes * height, 0x5A);
    MemSet(b, sizeof(BitmapType), 0);
    b->width = width;
    b->height = height;
    b->rowBytes = rowBytes;
    return b;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    BitmapType *b;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    b = made(8, 8);
    drawn("8 by 8 at 0 0", b, 0, 0);
    drawn("8 by 8 at 8 0", b, 8, 0);
    drawn("8 by 8 at 3 0", b, 3, 0);
    drawn("8 by 8 at 68 68", b, 68, 68);
    drawn("8 by 8 at 72 68", b, 72, 68);
    drawn("8 by 8 at 75 68", b, 75, 68);
    drawn("8 by 8 at 76 68", b, 76, 68);
    drawn("8 by 8 at 76 0", b, 76, 0);
    MemPtrFree(b);
    b = made(16, 8);
    drawn("16 by 8 at 0 0", b, 0, 0);
    drawn("16 by 8 at 3 0", b, 3, 0);
    MemPtrFree(b);
    b = made(8, 16);
    drawn("8 by 16 at 0 0", b, 0, 0);
    drawn("8 by 16 at 3 0", b, 3, 0);
    MemPtrFree(b);
    probeEnd();
    return 0;
}
