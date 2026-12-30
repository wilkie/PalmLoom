/*
 * As trapcost, of WinScrollRectangle: each way, not shifted and shifted,
 * the rectangle Erace scrolls its road in, one that nothing is left of,
 * and one clipped.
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

static void scrolls(const Char *name, Coord left, Coord top, Coord width, Coord height,
                    WinDirectionType way, Coord distance)
{
    RectangleType r, vacated;
    Int16 i;

    RctSetRectangle(&r, left, top, width, height);
    start();
    for (i = 0; i < 1000; i++)
        WinScrollRectangle(&r, way, distance, &vacated);
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    scrolls("32 by 16 up 1", 0, 40, 32, 16, winUp, 1);
    scrolls("32 by 16 down 1", 0, 40, 32, 16, winDown, 1);
    scrolls("32 by 16 left 1", 0, 40, 32, 16, winLeft, 1);
    scrolls("32 by 16 right 1", 0, 40, 32, 16, winRight, 1);
    scrolls("32 by 16 left 16", 0, 40, 32, 16, winLeft, 16);
    scrolls("32 by 16 right 16", 0, 40, 32, 16, winRight, 16);
    scrolls("88 by 142 down 2", 18, 18, 88, 142, winDown, 2);
    scrolls("160 by 100 up 11", 0, 20, 160, 100, winUp, 11);
    scrolls("32 by 16 down 16", 0, 40, 32, 16, winDown, 16);
    scrolls("past the display's left", -8, 40, 32, 16, winDown, 1);
    probeEnd();
    return 0;
}
