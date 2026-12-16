/*
 * As trapcost, of what games call most: WinCopyRectangle of the display
 * to itself, a word's or a pixel off; WinFillRectangle; WinDrawLine
 * across, down and aslant; WinDrawBitmap of a bitmap the probe makes, of
 * 16, 32 and 64 square; MemHandleLock with MemHandleUnlock, and MemPtrNew
 * with MemPtrFree.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_BITMAPS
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

static void copy(const Char *name, Int16 x, Int16 w, Int16 h, Int16 toX, Int32 n)
{
    RectangleType r;
    WinHandle display = WinGetDisplayWindow();
    Int32 i;

    r.topLeft.x = x;
    r.topLeft.y = 0;
    r.extent.x = w;
    r.extent.y = h;
    start();
    for (i = 0; i < n; i++)
        WinCopyRectangle(display, display, &r, toX, 80, winPaint);
    report(name);
}

static void fill(const Char *name, Int16 w, Int16 h, Int32 n)
{
    RectangleType r;
    Int32 i;

    r.topLeft.x = 0;
    r.topLeft.y = 20;
    r.extent.x = w;
    r.extent.y = h;
    start();
    for (i = 0; i < n; i++)
        WinFillRectangle(&r, 0);
    report(name);
}

static void line(const Char *name, Int16 x2, Int16 y2, Int32 n)
{
    Int32 i;

    start();
    for (i = 0; i < n; i++)
        WinDrawLine(10, 20, x2, y2);
    report(name);
}

static void bitmap(const Char *name, Int16 size, Int32 n)
{
    UInt16 rowBytes = (UInt16)(((size + 15) / 16) * 2);
    BitmapType *b = MemPtrNew(sizeof(BitmapType) + rowBytes * size);
    Int32 i;

    MemSet(b, sizeof(BitmapType) + rowBytes * size, 0x5A);
    MemSet(b, sizeof(BitmapType), 0);
    b->width = size;
    b->height = size;
    b->rowBytes = rowBytes;
    start();
    for (i = 0; i < n; i++)
        WinDrawBitmap(b, 8, 8);
    report(name);
    MemPtrFree(b);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int32 i;
    MemHandle h;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    copy("WinCopyRectangle of 32 by 32 to a word's place, 2,000", 0, 32, 32, 64, 2000);
    copy("WinCopyRectangle of 32 by 32 to a pixel off, 2,000", 0, 32, 32, 65, 2000);
    copy("WinCopyRectangle of 32 by 64 to a word's place, 2,000", 0, 32, 64, 64, 2000);
    copy("WinCopyRectangle of 128 by 32 to a word's place, 2,000", 0, 128, 32, 16, 2000);

    fill("WinFillRectangle of 40 by 20, 2,000", 40, 20, 2000);
    fill("WinFillRectangle of 40 by 80, 2,000", 40, 80, 2000);
    fill("WinFillRectangle of 160 by 20, 2,000", 160, 20, 2000);

    line("WinDrawLine across, 100, 5,000", 110, 20, 5000);
    line("WinDrawLine down, 100, 5,000", 10, 120, 5000);
    line("WinDrawLine aslant, 100 by 50, 500", 110, 70, 500);
    line("WinDrawLine of a dot, 5,000", 10, 20, 5000);

    bitmap("WinDrawBitmap of 16 square, 2,000", 16, 2000);
    bitmap("WinDrawBitmap of 32 square, 2,000", 32, 2000);
    bitmap("WinDrawBitmap of 64 square, 500", 64, 500);

    h = MemHandleNew(64);
    start();
    for (i = 0; i < 2000L; i++) {
        MemHandleLock(h);
        MemHandleUnlock(h);
    }
    report("MemHandleLock and MemHandleUnlock, 2,000");
    MemHandleFree(h);

    start();
    for (i = 0; i < 1000L; i++)
        MemPtrFree(MemPtrNew(64));
    report("MemPtrNew of 64 and MemPtrFree, 1,000");

    probeEnd();
    return 0;
}
