/*
 * As trapcost, of the Graffiti shortcuts' calls: one read by its name,
 * the first, a later one and none; a name by its place; one added and
 * deleted in turn. Then MemHandleSize, StrPrintF and Crc16CalcBlock, fitted to
 * traces of programs, by loops.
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

static void read(const Char *name, const Char *macro)
{
    UInt8 data[64];
    UInt16 length;
    Int16 i;

    start();
    for (i = 0; i < 100; i++) {
        length = sizeof data;
        GrfGetMacro((Char *)macro, data, &length);
    }
    report(name);
}

static void named(const Char *name, UInt16 index)
{
    Char text[32];
    Int16 i;

    start();
    for (i = 0; i < 100; i++)
        GrfGetMacroName(index, text);
    report(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Char names[4][32], text[40];
    UInt8 block[256];
    MemHandle h;
    Int16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    GrfGetMacroName(0, names[0]);
    GrfGetMacroName(8, names[1]);
    GrfGetMacroName(17, names[2]);
    read("GrfGetMacro of the first, 100", names[0]);
    read("GrfGetMacro of the ninth, 100", names[1]);
    read("GrfGetMacro of the eighteenth, 100", names[2]);
    read("GrfGetMacro of none, 100", "zq");
    named("GrfGetMacroName 0, 100", 0);
    named("GrfGetMacroName 8, 100", 8);
    named("GrfGetMacroName 17, 100", 17);
    named("GrfGetMacroName 60, 100", 60);
    start();
    for (i = 0; i < 20; i++) {
        GrfAddMacro("zq", (UInt8 *)"Hello", 5);
        GrfDeleteMacro(18);
    }
    report("GrfAddMacro and GrfDeleteMacro, 20");
    start();
    for (i = 0; i < 20; i++) {
        GrfAddMacro("aa", (UInt8 *)"Hello", 5);
        GrfDeleteMacro(0);
    }
    report("GrfAddMacro and GrfDeleteMacro at the front, 20");
    h = MemHandleNew(100);
    start();
    for (i = 0; i < 2000; i++)
        MemHandleSize(h);
    report("MemHandleSize, 2000");
    MemHandleFree(h);
    start();
    for (i = 0; i < 500; i++)
        StrPrintF(text, "number %d", 1996);
    report("StrPrintF number %d of 1996, 500");
    start();
    for (i = 0; i < 500; i++)
        StrPrintF(text, "%ld", 75614L);
    report("StrPrintF %ld of 75614, 500");
    start();
    for (i = 0; i < 500; i++)
        StrPrintF(text, "%s and %x", "stripe", 77);
    report("StrPrintF %s and %x, 500");
    MemSet(block, sizeof block, 7);
    start();
    for (i = 0; i < 200; i++)
        Crc16CalcBlock(block, sizeof block, 0);
    report("Crc16CalcBlock of 256, 200");
    probeEnd();
    return 0;
}
