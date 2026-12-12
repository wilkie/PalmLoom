/*
 * SysGetOSVersionString: the string it gives, the size of its chunk, the
 * chunk's heap and owner check by MemPtrHeapID, and whether it is a new
 * chunk each call; then MemPtrFree of each, answered nought.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Char *first, *second;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    first = SysGetOSVersionString();
    second = SysGetOSVersionString();
    number("given", "first", first != 0);
    if (first) {
        probe("string", "first", first);
        number("length", "first", (Int32)StrLen(first));
        number("size", "first", (Int32)MemPtrSize(first));
        number("heap", "first", (Int32)MemPtrHeapID(first));
    }
    number("same chunk", "second", first == second);
    if (second)
        probe("string", "second", second);
    if (first)
        number("free", "first", MemPtrFree(first));
    if (second && second != first)
        number("free", "second", MemPtrFree(second));
    probeEnd();
    return 0;
}
