/*
 * Where the system finds the pen below the screen: the host taps (80, 160),
 * and on to (80, 219), and each penDownEvent's point is recorded.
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
    for (i = 0; i < 60; i++) {
        StrCopy(args, "tap ");
        p = probeNumber(args + 4, 80);
        *p++ = ' ';
        p = probeNumber(p, 160 + i);
        StrCopy(p, " after ");
        probeNumber(p + 7, 1000 + i * 240);
        probe("pen", args, "100");
    }
    while (downs < 60) {
        EvtGetEvent(&event, evtWaitForever);
        if (event.eType != penDownEvent)
            continue;
        p = probeNumber(probeResult, event.screenX);
        *p++ = ' ';
        probeNumber(p, event.screenY);
        probeNumber(args, 160 + downs++);
        probe("down", args, probeResult);
    }
    probeEnd();
    return 0;
}
