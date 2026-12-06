/*
 * PrefGetPreference of each choice, in order, as far as the ROM answers:
 * the debug ROM stops at choice 37;
 * and LocGetNumberSeparators of each number format.
 */

#include "probe.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 i;
    Char args[16], thousands[2], decimal[2];
    Char *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    for (i = 0; i < 5; i++) {
        thousands[0] = thousands[1] = decimal[0] = decimal[1] = 0;
        LocGetNumberSeparators((NumberFormatType)i, thousands, decimal);
        StrCopy(args, "format ");
        probeNumber(args + 7, i);
        p = probeNumber(probeResult, (UInt8)thousands[0]);
        *p++ = ' ';
        probeNumber(p, (UInt8)decimal[0]);
        probe("separators", args, probeResult);
    }
    for (i = 0; i < 37; i++) {
        StrCopy(args, "choice ");
        probeNumber(args + 7, i);
        probeNumber(probeResult, (Int32)PrefGetPreference((SystemPreferencesChoice)i));
        probe("preference", args, probeResult);
    }

    probeEnd();
    return 0;
}
