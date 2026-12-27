/*
 * As trapcost, of WinDrawChars of ten digits cut by the display's edges:
 * at its left through a character and between two, its top, its bottom,
 * its right through a character, and a corner; and of ten characters the
 * font has not, below its first and marked none in the standard font, and
 * past the symbol font's last, with FntCharsWidth of each.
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

static void at(const Char *name, const Char *text, Coord x, Coord y)
{
    Int16 i;

    start();
    for (i = 0; i < 500; i++)
        WinDrawChars(text, 10, x, y);
    report(name);
}

static void wide(const Char *name, const Char *text)
{
    Int32 i, sink = 0;

    start();
    for (i = 0; i < 10000L; i++)
        sink += FntCharsWidth(text, 10);
    report(name);
    probeNumber(probeResult, sink / 10000L);
    probe("width", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char digits[] = "0123456789";
    static const Char below[] = "\1\2\3\4\5\6\7\1\2\3";
    static const Char none[] = "\20\21\22\23\24\25\26\27\30\31";

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    at("cut at the left, 500", digits, -7, 0);
    at("cut at the left between two, 500", digits, -10, 0);
    at("cut at the top, 500", digits, 0, -4);
    at("cut at the bottom, 500", digits, 0, 155);
    at("cut at the right, 500", digits, 127, 0);
    at("cut at the left and the top, 500", digits, -7, -4);
    at("cut at the right and the bottom, 500", digits, 127, 155);
    at("below the first, 500", below, 0, 0);
    at("marked none, 500", none, 0, 0);
    wide("FntCharsWidth, below the first, 10,000", below);
    wide("FntCharsWidth, marked none, 10,000", none);
    FntSetFont(symbolFont);
    at("past the last, 500", digits, 0, 0);
    wide("FntCharsWidth, past the last, 10,000", digits);
    probeEnd();
    return 0;
}
