/*
 * As trapcost, of rectangles' frames and round corners:
 * WinDrawRectangleFrame of each frame, WinDrawGrayRectangleFrame,
 * WinDrawRectangle and WinEraseRectangle with corners of 3 and 6, each of
 * 40 by 20, 40 by 80 and 120 by 20 pixels. Each 200 times, and 200 of
 * TimGetTicks for the loop's own measure.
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

static const Int16 sizes[3][2] = { { 40, 20 }, { 40, 80 }, { 120, 20 } };

static void size(Char *label, const Char *what, Int16 kind, Int16 n)
{
    StrCopy(label, what);
    StrIToA(label + StrLen(label), kind);
    StrCat(label, ", ");
    StrIToA(label + StrLen(label), sizes[n][0]);
    StrCat(label, " by ");
    StrIToA(label + StrLen(label), sizes[n][1]);
}

static void frames(const Char *what, FrameType frame, Boolean gray)
{
    Int16 i, n;
    RectangleType r;
    Char label[48];
    for (n = 0; n < 3; n++) {
        RctSetRectangle(&r, 20, 30, sizes[n][0], sizes[n][1]);
        start();
        if (gray)
            for (i = 0; i < TIMES; i++)
                WinDrawGrayRectangleFrame(frame, &r);
        else
            for (i = 0; i < TIMES; i++)
                WinDrawRectangleFrame(frame, &r);
        size(label, what, frame, n);
        report(label);
    }
}

static void round(const Char *what, UInt16 corner, Boolean erase)
{
    Int16 i, n;
    RectangleType r;
    Char label[48];
    for (n = 0; n < 3; n++) {
        RctSetRectangle(&r, 20, 30, sizes[n][0], sizes[n][1]);
        start();
        if (erase)
            for (i = 0; i < TIMES; i++)
                WinEraseRectangle(&r, corner);
        else
            for (i = 0; i < TIMES; i++)
                WinDrawRectangle(&r, corner);
        size(label, what, corner, n);
        report(label);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 i;
    volatile UInt32 sink = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    start();
    for (i = 0; i < TIMES; i++)
        sink += TimGetTicks();
    report("TimGetTicks, 200");

    frames("frame ", simpleFrame, false);
    frames("frame ", rectangleFrame, false);
    frames("frame ", roundFrame, false);
    frames("frame ", boldRoundFrame, false);
    frames("frame ", popupFrame, false);
    frames("frame ", dialogFrame, false);
    frames("gray frame ", simpleFrame, true);
    round("rectangle, corner ", 0, false);
    round("rectangle, corner ", 3, false);
    round("rectangle, corner ", 6, false);
    round("erased, corner ", 3, true);
    round("erased, corner ", 6, true);
    probeEnd();
    return 0;
}
