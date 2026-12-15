/*
 * SysRandom: the numbers it gives from the seed the reset leaves, and
 * after seeds of 1, 12345, -1 and 0x7FFFFFFF; each seeded call's own
 * answer first, then the next calls of 0.
 */

#include "probe.h"

static void run(const Char *name, Int32 seed, UInt16 count)
{
    Char text[200], *end = text;
    UInt16 i;

    end = probeNumber(end, SysRandom(seed));
    for (i = 0; i < count; i++) {
        *end++ = ' ';
        end = probeNumber(end, SysRandom(0));
    }
    probe("random", name, text);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    run("as the reset leaves it", 0, 8);
    run("seed 1", 1, 12);
    run("seed 12345", 12345, 8);
    run("seed -1", -1, 6);
    run("seed 0x7FFFFFFF", 0x7FFFFFFFL, 6);
    run("seed 1 again", 1, 3);
    probeEnd();
    return 0;
}
