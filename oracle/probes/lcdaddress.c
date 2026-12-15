/*
 * The display controller's screen start address, LSSA at 0xFFFA00, as a
 * program reads it to find the screen's bits itself: a long, and the
 * display window's bits beside it; then read as two words.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 lssa;
    UInt32 bits;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    lssa = *(volatile UInt32 *)0xFFFFFA00;
    bits = (UInt32)((WindowType *)WinGetDisplayWindow())->displayAddrV20;
    number("LSSA", "is the display's bits", lssa == bits);
    number("LSSA", "less the display's bits", (Int32)(lssa - bits));
    number("LSSA", "its words are the display's bits",
           (((UInt32)*(volatile UInt16 *)0xFFFFFA00 << 16) | *(volatile UInt16 *)0xFFFFFA02) == bits);
    probeEnd();
    return 0;
}
