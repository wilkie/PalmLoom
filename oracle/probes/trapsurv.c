/*
 * A survey of the trap table: for every system trap Palm's SDK 3.5 names,
 * where this ROM's routine for it is.
 *
 * One record a selector, `A000` on. The answer is where SysGetTrapAddress
 * says the routine is, as a kind and never an address:
 *
 * * `rom`: in the ROM. The ordinary case.
 * * `ram`: in RAM: something patched it, or the OS put it there.
 * * `unimplemented`: the routine SysUnimplemented has. A trap the SDK
 *   names and this OS has not.
 *
 * The SDK names more traps than an older OS has, and SysGetTrapAddress does
 * not refuse a selector past the end of the table: it answers with whatever
 * follows the table in memory. (Measured on OS 3.0: after `A349` come
 * values that are no address of anything.) So the survey ends at the first
 * selector whose routine is neither in ROM nor in RAM, and says where:
 * `end`, `table`. What is after it is not the OS's answer to anything.
 *
 * `count` is how many of each kind before the end. PalmLoom's own table of
 * the traps it keeps is held to this.
 */

#include "probe.h"

/* The Palm III's ROM, as the DragonBall's chip select places it. */
#define ROM_FIRST 0x10C00000UL
#define ROM_AFTER 0x10E00000UL
/* RAM is from 0; the largest a Palm III is given is 8 MB. */
#define RAM_AFTER 0x00800000UL

static const Char *kind(UInt32 address, UInt32 unimplemented)
{
    if (address == unimplemented)
        return "unimplemented";
    if (address >= ROM_FIRST && address < ROM_AFTER)
        return "rom";
    if (address < RAM_AFTER)
        return "ram";
    return "elsewhere";
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char digits[] = "0123456789ABCDEF";
    UInt32 unimplemented;
    UInt16 trap;
    Int32 rom = 0, ram = 0, missing = 0;
    Char selector[5];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    unimplemented = (UInt32)SysGetTrapAddress(sysTrapSysUnimplemented);

    probeNote("traps");
    for (trap = sysTrapBase; trap < sysTrapLastTrapNumber; trap++) {
        UInt32 address = (UInt32)SysGetTrapAddress(trap);
        const Char *is = kind(address, unimplemented);

        selector[0] = digits[(trap >> 12) & 15];
        selector[1] = digits[(trap >> 8) & 15];
        selector[2] = digits[(trap >> 4) & 15];
        selector[3] = digits[trap & 15];
        selector[4] = 0;
        if (is[0] == 'e')
            break;
        probe("trap", selector, is);

        if (is[0] == 'u')
            missing++;
        else if (is[1] == 'o')
            rom++;
        else
            ram++;
    }

    probeNote("end");
    probe("end", "table", trap < sysTrapLastTrapNumber ? selector : "the SDK's last");

    probeNote("count");
    probeNumber(probeResult, rom);
    probe("count", "rom", probeResult);
    probeNumber(probeResult, ram);
    probe("count", "ram", probeResult);
    probeNumber(probeResult, missing);
    probe("count", "unimplemented", probeResult);

    probeEnd();
    return 0;
}
