/*
 * As trapcost, of WinDrawBitmap of bitmaps compressed by rows, as games'
 * are: a byte of flags for each eight bytes of a row, a bit set for each
 * byte that differs from the row above, and those bytes, the size of it
 * all first. Of 64 and 128 across, 16 and 64 down: each byte differing
 * from the row above ("changing") or none past the first row ("still");
 * and the same bitmaps not compressed.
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

/* Each row's bytes 0x5A and 0xA5 in turn, row by row, so every byte differs
 * from the one above; or 0x5A throughout. */
static UInt8 byteAt(Boolean changing, Int16 row)
{
    return (UInt8)(changing && (row & 1) ? 0xA5 : 0x5A);
}

static BitmapType *made(Int16 width, Int16 height, Boolean compressed, Boolean changing)
{
    UInt16 rowBytes = (UInt16)(width / 8);
    UInt16 groups = (UInt16)((rowBytes + 7) / 8);
    UInt32 most = sizeof(BitmapType) + 2 + (UInt32)height * (rowBytes + groups);
    BitmapType *b = MemPtrNew(most);
    UInt8 *p;
    Int16 row, g, k;

    MemSet(b, most, 0);
    b->width = width;
    b->height = height;
    b->rowBytes = rowBytes;
    p = (UInt8 *)b + sizeof(BitmapType);
    if (!compressed) {
        for (row = 0; row < height; row++)
            for (k = 0; k < (Int16)rowBytes; k++)
                *p++ = byteAt(changing, row);
        return b;
    }
    b->flags.compressed = 1;
    p += 2;
    for (row = 0; row < height; row++) {
        for (g = 0; g < (Int16)groups; g++) {
            Int16 n = (Int16)rowBytes - g * 8;
            if (n > 8)
                n = 8;
            if (row == 0 || changing) {
                *p++ = (UInt8)(0xFF << (8 - n));
                for (k = 0; k < n; k++)
                    *p++ = byteAt(changing, row);
            } else {
                *p++ = 0;
            }
        }
    }
    {
        UInt8 *sized = (UInt8 *)b + sizeof(BitmapType);
        UInt16 size = (UInt16)(p - sized);
        sized[0] = (UInt8)(size >> 8);
        sized[1] = (UInt8)size;
    }
    return b;
}

static void timed(const Char *name, Int16 width, Int16 height, Boolean compressed,
                  Boolean changing, Int16 n)
{
    BitmapType *b = made(width, height, compressed, changing);
    Int16 i;

    start();
    for (i = 0; i < n; i++)
        WinDrawBitmap(b, 8, 8);
    report(name);
    MemPtrFree(b);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    timed("plain 64 by 16, 1,000", 64, 16, false, false, 1000);
    timed("plain 64 by 64, 500", 64, 64, false, false, 500);
    timed("still 64 by 16, 1,000", 64, 16, true, false, 1000);
    timed("still 64 by 64, 500", 64, 64, true, false, 500);
    timed("still 128 by 64, 300", 128, 64, true, false, 300);
    timed("changing 64 by 16, 1,000", 64, 16, true, true, 1000);
    timed("changing 64 by 64, 500", 64, 64, true, true, 500);
    timed("changing 128 by 64, 300", 128, 64, true, true, 300);
    probeEnd();
    return 0;
}
