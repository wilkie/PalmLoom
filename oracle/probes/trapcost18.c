/*
 * As trapcost, of WinSaveBits and WinRestoreBits, which a form saved
 * behind compresses a line at a time: of a blank screen and one whose
 * lines differ from the line above in every byte, which does not
 * compress, across 160, 80, 40 and 16 at 0 and 40 at 60, 160 lines high,
 * and across 160, 80 and 20 lines high, and blank 16 by 20; of black, and
 * of lines differing in half the bytes and in a quarter, across 160. Each
 * saved and restored 25 times, and saved and deleted 25 times, each
 * timed, and the saves that fail counted.
 */

#include "probe.h"

#define PAIRS 25

static void wait(void)
{
    UInt32 before = TimGetTicks();

    while (TimGetTicks() == before)
        ;
}

static void measure(const Char *name, Coord x, Coord width, Coord height)
{
    RectangleType r;
    WinHandle saved;
    UInt16 error;
    Int16 i;
    UInt32 before, failed = 0;

    RctSetRectangle(&r, x, 0, width, height);
    wait();
    before = TimGetTicks();
    for (i = 0; i < PAIRS; i++) {
        saved = WinSaveBits(&r, &error);
        if (saved)
            WinRestoreBits(saved, x, 0);
        else
            failed++;
    }
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("saved and restored, 25", name, probeResult);
    wait();
    before = TimGetTicks();
    for (i = 0; i < PAIRS; i++) {
        saved = WinSaveBits(&r, &error);
        if (saved)
            WinDeleteWindow(saved, false);
        else
            failed++;
    }
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("saved and deleted, 25", name, probeResult);
    probeNumber(probeResult, (Int32)failed);
    probe("failed", name, probeResult);
}

/* Every other line black across width: lines differing from the line
   above in those bytes. */
static void stripes(Coord width)
{
    RectangleType all;
    Coord y;

    RctSetRectangle(&all, 0, 0, 160, 160);
    WinEraseRectangle(&all, 0);
    for (y = 0; y < 160; y += 2)
        WinDrawLine(0, y, width - 1, y);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    RectangleType all;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    RctSetRectangle(&all, 0, 0, 160, 160);
    WinEraseRectangle(&all, 0);
    measure("blank", 0, 160, 160);
    measure("blank, 80", 0, 80, 160);
    measure("blank, 40", 0, 40, 160);
    measure("blank, 16", 0, 16, 160);
    measure("blank, 40 at 60", 60, 40, 160);
    measure("blank, 80 lines", 0, 160, 80);
    measure("blank, 20 lines", 0, 160, 20);
    measure("blank, 16 by 20 lines", 0, 16, 20);
    WinDrawRectangle(&all, 0);
    measure("black", 0, 160, 160);
    stripes(160);
    measure("every byte differing", 0, 160, 160);
    measure("every byte differing, 80", 0, 80, 160);
    measure("every byte differing, 40", 0, 40, 160);
    measure("every byte differing, 16", 0, 16, 160);
    measure("every byte differing, 40 at 60", 60, 40, 160);
    measure("every byte differing, 80 lines", 0, 160, 80);
    measure("every byte differing, 20 lines", 0, 160, 20);
    stripes(80);
    measure("half the bytes differing", 0, 160, 160);
    stripes(40);
    measure("a quarter differing", 0, 160, 160);
    WinEraseRectangle(&all, 0);

    probeEnd();
    return 0;
}
