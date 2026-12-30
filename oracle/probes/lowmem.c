#include "probe.h"

/*
 * Low memory, as a launched application finds it: the processor's vectors a
 * long at a time, and what is after them up to the trap table; and StrLen
 * and FldCalcFieldHeight of a nil pointer, the first of which reads the
 * vectors as text. The debug ROM stops at
 * any of it, so this is the retail ROM's alone.
 */
UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 i;
    if (cmd != sysAppLaunchCmdNormalLaunch) return 0;
    if (!probeOpen()) return 0;
    probeNumber(probeResult, StrLen((const Char *)0));
    probe("strlen", "", probeResult);
    probeNumber(probeResult, FldCalcFieldHeight((const Char *)0, 20));
    probe("lines", "nil in 20", probeResult);
    for (i = 0; i < 48; i++) {
        probeNumber(probeArgs, i);
        probeHex(probeResult, (const UInt8 *)0 + i * 4, 4);
        probe("vector", probeArgs, probeResult);
    }
    for (i = 0xC0; i < 0x720; i += 32) {
        probeNumber(probeArgs, i);
        probeHex(probeResult, (const UInt8 *)0 + i, 32);
        probe("globals", probeArgs, probeResult);
    }
    probeEnd();
    return 0;
}
