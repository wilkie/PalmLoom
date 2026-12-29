/*
 * As trapcost, of WinDrawBitmap as Pocket Racer draws its road: 10 by 10,
 * 13 by 15 and 16 by 21 at columns 0, 5 and 10, and 10 by 16 and 16 by 21
 * partly below the display; 10 by 16 compressed, its rows alike and each
 * unlike the one above, at columns 0, 10 and 110, and 12 and 4 of its
 * rows and none on the display; each 1,000 times.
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

/* 10 by 16, compressed: a row's flags and its two bytes, or no bytes. */
static BitmapType *packed(Boolean unlike)
{
    BitmapType *b = MemPtrNew(sizeof(BitmapType) + 2 + 16 * 3);
    UInt8 *p = (UInt8 *)(b + 1);
    UInt16 size;
    Int16 row;

    MemSet(b, sizeof(BitmapType), 0);
    b->width = 10;
    b->height = 16;
    b->rowBytes = 2;
    b->flags.compressed = 1;
    p += 2;
    for (row = 0; row < 16; row++) {
        if (row == 0 || unlike) {
            *p++ = 0xC0;
            *p++ = 0x5A ^ row;
            *p++ = 0x40;
        } else
            *p++ = 0;
    }
    size = (UInt16)(p - (UInt8 *)(b + 1));
    MemMove(b + 1, &size, 2);
    return b;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    BitmapType *b;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    b = made(10, 10);
    drawn("10 by 10 at 0 48", b, 0, 48);
    drawn("10 by 10 at 5 48", b, 5, 48);
    drawn("10 by 10 at 10 48", b, 10, 48);
    MemPtrFree(b);
    b = made(13, 15);
    drawn("13 by 15 at 0 48", b, 0, 48);
    drawn("13 by 15 at 5 48", b, 5, 48);
    drawn("13 by 15 at 10 48", b, 10, 48);
    MemPtrFree(b);
    b = made(16, 21);
    drawn("16 by 21 at 0 48", b, 0, 48);
    drawn("16 by 21 at 5 48", b, 5, 48);
    drawn("16 by 21 at 10 48", b, 10, 48);
    drawn("16 by 21 at 0 150", b, 0, 150);
    drawn("16 by 21 at 10 150", b, 10, 150);
    MemPtrFree(b);
    b = made(10, 16);
    drawn("10 by 16 at 10 48", b, 10, 48);
    drawn("10 by 16 at 10 148", b, 10, 148);
    drawn("10 by 16 at 10 156", b, 10, 156);
    MemPtrFree(b);
    b = packed(false);
    drawn("alike, at 0 48", b, 0, 48);
    drawn("alike, at 10 48", b, 10, 48);
    drawn("alike, at 110 48", b, 110, 48);
    drawn("alike, at 10 148", b, 10, 148);
    drawn("alike, at 10 156", b, 10, 156);
    drawn("alike, at 10 160", b, 10, 160);
    MemPtrFree(b);
    b = packed(true);
    drawn("unlike, at 0 48", b, 0, 48);
    drawn("unlike, at 10 48", b, 10, 48);
    drawn("unlike, at 110 48", b, 110, 48);
    drawn("unlike, at 10 148", b, 10, 148);
    drawn("unlike, at 10 156", b, 10, 156);
    drawn("unlike, at 10 160", b, 10, 160);
    MemPtrFree(b);
    probeEnd();
    return 0;
}
