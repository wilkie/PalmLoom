/*
 * The interrupt controller's registers as Palm OS leaves them, as a program
 * reads them: the vector, the control, the mask, the wakeup's mask, and
 * the status and pending, but for what changes as it is read; the mask
 * written with the pen's interrupt set, read, and put back; the LCD's
 * polarity, 1 and 3 and 0 written and read.
 */

#include "probe.h"

static void word(const Char *name, UInt32 address)
{
    UInt16 value = *(volatile UInt16 *)address;

    probeHex(probeResult, (UInt8 *)&value, 2);
    probe("word", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 mask;
    UInt8 polarity;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    word("F300", 0xFFFFF300UL);
    word("F302", 0xFFFFF302UL);
    word("F304", 0xFFFFF304UL);
    word("F306", 0xFFFFF306UL);
    word("F308", 0xFFFFF308UL);
    word("F30A", 0xFFFFF30AUL);
    word("F30C", 0xFFFFF30CUL);
    word("F30E", 0xFFFFF30EUL);
    word("F310", 0xFFFFF310UL);
    word("F312", 0xFFFFF312UL);
    mask = *(volatile UInt32 *)0xFFFFF304UL;
    *(volatile UInt32 *)0xFFFFF304UL = mask | 0x00100000UL;
    word("F304, bit 20 set", 0xFFFFF304UL);
    word("F306, bit 20 set", 0xFFFFF306UL);
    *(volatile UInt32 *)0xFFFFF304UL = mask;
    word("F304, back", 0xFFFFF304UL);
    polarity = *(volatile UInt8 *)0xFFFFFA21UL;
    probeNumber(probeResult, polarity);
    probe("polarity", "", probeResult);
    *(volatile UInt8 *)0xFFFFFA21UL = 1;
    probeNumber(probeResult, *(volatile UInt8 *)0xFFFFFA21UL);
    probe("polarity", "1", probeResult);
    *(volatile UInt8 *)0xFFFFFA21UL = 3;
    probeNumber(probeResult, *(volatile UInt8 *)0xFFFFFA21UL);
    probe("polarity", "3", probeResult);
    *(volatile UInt8 *)0xFFFFFA21UL = 0;
    probeNumber(probeResult, *(volatile UInt8 *)0xFFFFFA21UL);
    probe("polarity", "0", probeResult);
    probeEnd();
    return 0;
}
