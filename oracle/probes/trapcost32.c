/*
 * As trapcost16, by where the bitmap is in memory: 8 by 8, its header on
 * a long word and on a word between two, drawn at columns 0 and 8, rows 0
 * and 8, and outside the clip, below the display and right of it; each
 * 4,000 times, and as many turns of the loop with a call that does next to
 * nothing.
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
    for (i = 0; i < 4000; i++)
        WinDrawBitmap(b, x, y);
    report(name);
}

static void placed(BitmapType *b, UInt16 off)
{
    Char name[32];
    static const Coord at[6][2] = { { 0, 0 }, { 0, 8 }, { 8, 0 }, { 8, 8 }, { 0, 160 }, { 160, 0 } };
    UInt16 i;

    MemSet(b, sizeof(BitmapType) + 16, 0x5A);
    MemSet(b, sizeof(BitmapType), 0);
    b->width = 8;
    b->height = 8;
    b->rowBytes = 2;
    for (i = 0; i < 6; i++) {
        StrPrintF(name, "%d past at %d %d", off, at[i][0], at[i][1]);
        drawn(name, b, at[i][0], at[i][1]);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt8 *room;
    Int16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    room = MemPtrNew(64);
    room += (4 - ((UInt32)room & 3)) & 3;
    placed((BitmapType *)room, 0);
    placed((BitmapType *)(room + 2), 2);
    start();
    for (i = 0; i < 4000; i++)
        FntGetFont();
    report("FntGetFont");
    probeEnd();
    return 0;
}
