/*
 * Where the system finds the pen: the host taps (0, 0), (1, 1) and on to
 * (159, 159), and each penDownEvent's point is recorded.
 */

#include "probe.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType event;
    Char args[40];
    Char *p;
    Int32 i;
    UInt16 downs = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (i = 0; i < 160; i++) {
        StrCopy(args, "tap ");
        p = probeNumber(args + 4, i);
        *p++ = ' ';
        p = probeNumber(p, i);
        StrCopy(p, " after ");
        probeNumber(p + 7, 1000 + i * 240);
        probe("pen", args, "100");
    }
    while (downs < 160) {
        EvtGetEvent(&event, evtWaitForever);
        if (event.eType != penDownEvent)
            continue;
        p = probeNumber(probeResult, event.screenX);
        *p++ = ' ';
        probeNumber(p, event.screenY);
        probeNumber(args, downs++);
        probe("down", args, probeResult);
    }
    probeEnd();
    return 0;
}
