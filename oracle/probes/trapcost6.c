/*
 * As trapcost, of MemPtrNew and MemChunkFree apart, as a game's start-up
 * makes many chunks before it frees any: so many chunks of 16 bytes made
 * in a run, timed, and then freed in the order made, timed, at 200, 400
 * and 800 chunks; and PrefGetAppPreferencesV10, which finds nothing on
 * Palm OS 3.0 (prefv10).
 */

#include "probe.h"

static MemPtr chunks[800];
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

static void run(const Char *made, const Char *freed, Int16 each)
{
    Int16 i;

    start();
    for (i = 0; i < each; i++)
        chunks[i] = MemPtrNew(16);
    report(made);
    start();
    for (i = 0; i < each; i++)
        MemChunkFree(chunks[i]);
    report(freed);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int32 i;
    UInt8 buffer[8];
    UInt16 size;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    run("MemPtrNew, 200 in a run", "MemChunkFree, 200 in a run", 200);
    run("MemPtrNew, 400 in a run", "MemChunkFree, 400 in a run", 400);
    run("MemPtrNew, 800 in a run", "MemChunkFree, 800 in a run", 800);
    start();
    for (i = 0; i < 2000; i++) {
        size = sizeof(buffer);
        PrefGetAppPreferencesV10('PLpb', 1, buffer, size);
    }
    report("PrefGetAppPreferencesV10, 2,000");
    probeEnd();
    return 0;
}
