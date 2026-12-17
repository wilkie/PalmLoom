/*
 * As trapcost, of WinDrawRectangle of 40 by 20, 40 by 80 and 160 by 20,
 * square-cornered; WinSetClip with WinResetClip; and WinDrawChars of ten
 * characters with the clip around all of them, the first half and none,
 * as Invaders draws its score; and, unclipped, the ten at column 10 and
 * "Palm OS Pa" at column 0, to tell the text from where it is drawn.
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

static void drawn(const Char *name, Coord width, Coord height)
{
    RectangleType r;
    Int16 i;

    RctSetRectangle(&r, 0, 0, width, height);
    start();
    for (i = 0; i < 500; i++)
        WinDrawRectangle(&r, 0);
    report(name);
}

static void chars(const Char *name, Coord left, Coord width)
{
    RectangleType r;
    Int16 i;

    RctSetRectangle(&r, left, 0, width, 20);
    WinSetClip(&r);
    start();
    for (i = 0; i < 500; i++)
        WinDrawChars("0123456789", 10, 0, 0);
    report(name);
    WinResetClip();
}

static void at(const Char *name, const Char *text, Coord x)
{
    Int16 i;

    start();
    for (i = 0; i < 500; i++)
        WinDrawChars(text, 10, x, 0);
    report(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    RectangleType r;
    Int16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    drawn("WinDrawRectangle 40 by 20, 500", 40, 20);
    drawn("WinDrawRectangle 40 by 80, 500", 40, 80);
    drawn("WinDrawRectangle 160 by 20, 500", 160, 20);
    RctSetRectangle(&r, 0, 0, 80, 20);
    start();
    for (i = 0; i < 2000; i++) {
        WinSetClip(&r);
        WinResetClip();
    }
    report("WinSetClip and WinResetClip, 2,000");
    chars("WinDrawChars of 10, clip around all, 500", 0, 160);
    chars("WinDrawChars of 10, clip the first half, 500", 0, 25);
    chars("WinDrawChars of 10, clip none of them, 500", 100, 20);
    at("WinDrawChars of the 10 at column 10, 500", "0123456789", 10);
    at("WinDrawChars of Palm OS Pa at column 0, 500", "Palm OS Pa", 0);
    probeEnd();
    return 0;
}
