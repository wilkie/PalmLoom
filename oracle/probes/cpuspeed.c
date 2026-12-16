/*
 * How fast the processor runs against the system's ticks: TimGetTicks
 * before and after loops of known clocks on a 68000 -- DBRA alone (10 a
 * pass taken), DBRA with a long read of RAM (12 more), and with one of
 * the ROM (12 more) -- each of 2,621,440 passes, interrupts left on.
 */

#include "probe.h"

static UInt32 ramWord[2];

static UInt32 timed(Int16 kind)
{
    UInt32 before, after;

    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
    if (kind == 0) {
        asm volatile(
            "move.l #39, %%d1\n"
            "1: move.w #0xFFFF, %%d0\n"
            "2: dbra %%d0, 2b\n"
            "dbra %%d1, 1b\n"
            : : : "d0", "d1");
    } else if (kind == 1) {
        asm volatile(
            "move.l %0, %%a0\n"
            "move.l #39, %%d1\n"
            "1: move.w #0xFFFF, %%d0\n"
            "2: move.l (%%a0), %%d2\n"
            "dbra %%d0, 2b\n"
            "dbra %%d1, 1b\n"
            : : "g"(ramWord) : "d0", "d1", "d2", "a0");
    } else {
        asm volatile(
            "move.l #0x10C00000, %%a0\n"
            "move.l #39, %%d1\n"
            "1: move.w #0xFFFF, %%d0\n"
            "2: move.l (%%a0), %%d2\n"
            "dbra %%d0, 2b\n"
            "dbra %%d1, 1b\n"
            : : : "d0", "d1", "d2", "a0");
    }
    after = TimGetTicks();
    return after - before;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    probeNumber(probeResult, (Int32)timed(0));
    probe("ticks", "dbra, 2,621,440 passes", probeResult);
    probeNumber(probeResult, (Int32)timed(1));
    probe("ticks", "read of RAM and dbra, 2,621,440 passes", probeResult);
    probeNumber(probeResult, (Int32)timed(2));
    probe("ticks", "read of ROM and dbra, 2,621,440 passes", probeResult);
    probeEnd();
    return 0;
}
