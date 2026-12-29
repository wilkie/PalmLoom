/*
 * Port D's registers but its data written and read back, 0 and 0x55, and
 * put back as they were: its directions, pullups, polarity, and its
 * interrupts and their edges.
 */

#include "probe.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt8 at[] = {0x18, 0x1A, 0x1C, 0x1D, 0x1F};
    volatile UInt8 *ports = (volatile UInt8 *)0xFFFFF400UL;
    Char name[12];
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (i = 0; i < 5; i++) {
        volatile UInt8 *port = ports + at[i];
        UInt8 was = *port, got[3];

        *port = 0;
        got[0] = *port;
        *port = 0x55;
        got[1] = *port;
        *port = was;
        got[2] = *port;
        StrPrintF(name, "%x", at[i]);
        probeHex(probeResult, got, 3);
        probe("written 00, 55, back", name, probeResult);
    }
    probeEnd();
    return 0;
}
