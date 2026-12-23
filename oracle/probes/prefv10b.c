/*
 * PrefGetAppPreferencesV10 of a creator with none, as List's of 'DATA':
 * its buffer filled with 0xAA first, its answer and the buffer's bytes
 * after; asked of 4, 16 and 40 bytes.
 */

#include "probe.h"

static void get(const Char *args, UInt16 size)
{
    UInt8 buffer[40];
    Boolean found;

    MemSet(buffer, sizeof buffer, 0xAA);
    found = PrefGetAppPreferencesV10('DATA', 1, buffer, size);
    StrPrintF(probeResult, "%d ", found);
    probeHex(probeResult + StrLen(probeResult), buffer, sizeof buffer);
    probe("PrefGetAppPreferencesV10", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    get("4", 4);
    get("16", 16);
    get("40", 40);
    probeEnd();
    return 0;
}
