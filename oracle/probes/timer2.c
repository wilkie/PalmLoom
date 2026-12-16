/*
 * The DragonBall's timers as a program reads them: timer 1's and timer
 * 2's control, prescaler, compare, capture, counter and status registers
 * (the MC68328's manual places them at 0xFFFFF600 and 0xFFFFF60C), read
 * once, then timer 2's counter read again and again across loops of known
 * clocks, as Galax reads it.
 */

#include "probe.h"

#define REG16(a) (*(volatile UInt16 *)(a))

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void spin(Int32 passes)
{
    volatile Int32 i;

    for (i = 0; i < passes; i++)
        ;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char *names[] = {"control", "prescaler", "compare",
                                  "capture", "counter", "status"};
    Char args[32];
    UInt16 i;
    UInt16 last, now;
    UInt16 changes = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    for (i = 0; i < 6; i++) {
        StrCopy(args, "timer 1 ");
        StrCat(args, names[i]);
        number("register", args, REG16(0xFFFFF600L + 2 * i));
    }
    for (i = 0; i < 6; i++) {
        StrCopy(args, "timer 2 ");
        StrCat(args, names[i]);
        number("register", args, REG16(0xFFFFF60CL + 2 * i));
    }

    last = REG16(0xFFFFF614L);
    for (i = 0; i < 200; i++) {
        spin(50);
        now = REG16(0xFFFFF614L);
        if (now != last)
            changes++;
        last = now;
    }
    number("timer 2 counter changes", "of 200 reads", changes);
    probeEnd();
    return 0;
}
