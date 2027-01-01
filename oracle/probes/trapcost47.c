/*
 * As trapcost, of WinDrawLine and WinEraseLine: across, down and aslant, of
 * several lengths, slopes and columns, and partly off the display.
 */

#include "probe.h"

#define TIMES 2000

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
    static const Coord lines[][4] = {
        { 40, 40, 40, 40 }, { 40, 40, 40, 41 }, { 40, 40, 40, 43 }, { 40, 40, 40, 46 },
        { 40, 40, 40, 60 }, { 40, 40, 40, 100 }, { 40, 40, 40, 140 }, { 43, 40, 43, 46 },
        { 47, 40, 47, 60 }, { 40, 46, 40, 40 }, { 40, 0, 40, 6 }, { 40, 150, 40, 200 },
        { 40, 40, 41, 40 }, { 40, 40, 46, 40 }, { 43, 40, 49, 40 }, { 40, 40, 100, 40 },
        { 43, 40, 103, 40 }, { 0, 40, 159, 40 }, { 103, 40, 43, 40 }, { 150, 40, 200, 40 },
        { 40, 40, 41, 41 }, { 40, 40, 46, 46 }, { 40, 40, 60, 60 }, { 40, 40, 60, 43 },
        { 40, 40, 43, 60 }, { 40, 40, 60, 50 }, { 40, 40, 50, 60 }, { 60, 60, 40, 40 },
        { 60, 40, 40, 60 }, { 150, 150, 170, 170 },
    };
    Char name[40];
    Int16 i, k, erase;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    for (k = 0; k < (Int16)(sizeof(lines) / sizeof(lines[0])); k++) {
        const Coord *l = lines[k];
        for (erase = 0; erase < 2; erase++) {
            if (erase && k % 5 != 3)
                continue;
            StrPrintF(name, "%s %d %d to %d %d", erase ? "erased" : "drawn", l[0], l[1], l[2], l[3]);
            start();
            if (erase)
                for (i = 0; i < TIMES; i++)
                    WinEraseLine(l[0], l[1], l[2], l[3]);
            else
                for (i = 0; i < TIMES; i++)
                    WinDrawLine(l[0], l[1], l[2], l[3]);
            report(name);
        }
    }
    probeEnd();
    return 0;
}
