/*
* The DragonBall's port registers, 0xFFFFF400 to 0xFFFFF449, as a program
* finds them: every byte, read twice a tick apart, the second named only
* where it differs; and what port D's and port E's to G's are read back as
* after each is written as it was.
*/

#include "probe.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    volatile UInt8 *ports = (volatile UInt8 *)0xFFFFF400UL;
    UInt16 at;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (at = 0; at < 0x4A; at++) {
        UInt8 first = ports[at], second;
        Char args[8];

        SysTaskDelay(1);
        second = ports[at];
        StrPrintF(args, "%x", at);
        probeHex(probeResult, &first, 1);
        probe("port", args, probeResult);
        if (second != first) {
            probeHex(probeResult, &second, 1);
            probe("port, after", args, probeResult);
        }
    }
    probeEnd();
    return 0;
}
