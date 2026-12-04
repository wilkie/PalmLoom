/*
 * The character attributes, as GetCharAttr gives them: a table of 256
 * words, one a character, of its classes (_XA, _XS, _BB, _CN, _DI, _LO,
 * _PU, _SP, _UP, _XD), which the macros of CharAttr.h read -- what
 * TxtCharIsPrint and its kin say. Recorded sixteen characters a record.
 */

#include "probe.h"

/* The SDK makes GetCharAttr a name to use the macros instead. */
const UInt16 *CharAttributes(void) SYS_TRAP(sysTrapGetCharAttr);

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    const UInt16 *table;
    UInt16 row;
    Char args[16];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    table = CharAttributes();
    for (row = 0; row < 16; row++) {
        StrCopy(args, "from ");
        probeNumber(args + 5, row * 16);
        probeHex(probeResult, (const UInt8 *)(table + row * 16), 32);
        probe("attributes", args, probeResult);
    }

    probeEnd();
    return 0;
}
