/*
 * The LCD controller's registers after ScrDisplayMode sets the screen two
 * bits deep, and after it sets it back to one: LVPW, LPICF, LCKCON, LLBAR,
 * LPOSR, LFRCM and LGPMR, and whether LSSA moved.
 */

#include "probe.h"

#define REG8(a) (*(volatile UInt8 *)(a))
#define REG16(a) (*(volatile UInt16 *)(a))
#define LSSA (*(volatile UInt32 *)0xFFFFFA00L)

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void registers(const Char *when, UInt32 start)
{
    Char args[32];

#define ONE(name, value)                 \
    StrCopy(args, when);                 \
    StrCat(args, " " name);              \
    number("register", args, value)

    ONE("LVPW", REG8(0xFFFFFA05L));
    ONE("LPICF", REG8(0xFFFFFA20L));
    ONE("LCKCON", REG8(0xFFFFFA27L));
    ONE("LLBAR", REG8(0xFFFFFA29L));
    ONE("LPOSR", REG8(0xFFFFFA2DL));
    ONE("LFRCM", REG8(0xFFFFFA31L));
    ONE("LGPMR", REG16(0xFFFFFA32L));
    ONE("LSSA moved", LSSA != start);
#undef ONE
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 depth = 2;
    UInt32 start;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    start = LSSA;
    number("set", "two", WinScreenMode(winScreenModeSet, 0, 0, &depth, 0));
    registers("two", start);
    depth = 1;
    number("set", "one", WinScreenMode(winScreenModeSet, 0, 0, &depth, 0));
    registers("one", start);
    probeEnd();
    return 0;
}
