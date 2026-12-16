/*
 * What the system's calls cost in the processor's time: TimGetTicks
 * before and after many calls of each of a few, at sizes enough to tell a
 * call's own cost from a byte's, a character's or a row's, as cpuspeed
 * times loops of known clocks. The loop's own clocks are the program's;
 * what is left over is the calls'.
 */

#include "probe.h"

static Char seventy[] =
    "Palm OS Palm OS Palm OS Palm OS Palm OS Palm OS Palm OS Palm OS Palm O";
static Char buffer[256];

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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int32 i;
    volatile UInt32 sink = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    start();
    for (i = 0; i < 100000L; i++)
        sink += i;
    report("the loop alone, 100,000");

    start();
    for (i = 0; i < 100000L; i++)
        sink += TimGetTicks();
    report("TimGetTicks, 100,000");

    start();
    for (i = 0; i < 100000L; i++)
        sink += SysRandom(0);
    report("SysRandom, 100,000");

    start();
    for (i = 0; i < 100000L; i++)
        sink += StrLen(seventy + 70);
    report("StrLen of 0, 100,000");
    start();
    for (i = 0; i < 100000L; i++)
        sink += StrLen(seventy + 63);
    report("StrLen of 7, 100,000");
    start();
    for (i = 0; i < 20000L; i++)
        sink += StrLen(seventy);
    report("StrLen of 70, 20,000");

    start();
    for (i = 0; i < 100000L; i++)
        sink += (UInt32)StrCopy(buffer, seventy + 63);
    report("StrCopy of 7, 100,000");
    start();
    for (i = 0; i < 20000L; i++)
        sink += (UInt32)StrCopy(buffer, seventy);
    report("StrCopy of 70, 20,000");

    start();
    for (i = 0; i < 100000L; i++)
        MemSet(buffer, 16, (UInt8)i);
    report("MemSet of 16, 100,000");
    start();
    for (i = 0; i < 20000L; i++)
        MemSet(buffer, 160, (UInt8)i);
    report("MemSet of 160, 20,000");

    start();
    for (i = 0; i < 100000L; i++)
        MemMove(buffer + 16, buffer, 16);
    report("MemMove of 16, 100,000");
    start();
    for (i = 0; i < 20000L; i++)
        MemMove(buffer + 80, buffer, 160);
    report("MemMove of 160, 20,000");

    start();
    for (i = 0; i < 100000L; i++)
        sink += FntCharsWidth(seventy, 1);
    report("FntCharsWidth of 1, 100,000");
    start();
    for (i = 0; i < 100000L; i++)
        sink += FntCharsWidth(seventy, 7);
    report("FntCharsWidth of 7, 100,000");
    start();
    for (i = 0; i < 20000L; i++)
        sink += FntCharsWidth(seventy, 70);
    report("FntCharsWidth of 70, 20,000");

    probeEnd();
    return 0;
}
