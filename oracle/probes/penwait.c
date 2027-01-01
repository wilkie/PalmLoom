/*
 * EvtGetEvent asked with a timeout of some ticks while the pen is down,
 * held still or moved: how many nilEvents and penMoveEvents come of it
 * till the pen is up, how long the longest of them took, and when it is up,
 * in tens of ticks.
 */

#include "probe.h"

static void ask(const Char *name, const Char *pen, Int32 timeout)
{
    UInt32 start = 0, before, now, until = TimGetTicks() + 120;
    UInt32 nils = 0, moves = 0, longest = 0, up = 0;
    Boolean down = false;
    EventType e;
    Char *p = probeResult;

    probe("pen", pen, "400");
    do {
        before = TimGetTicks();
        EvtGetEvent(&e, timeout);
        now = TimGetTicks();
        if (e.eType == penDownEvent) {
            down = true;
            start = now;
            continue;
        }
        if (e.eType == penUpEvent) {
            up = now - start;
            break;
        }
        if (!down)
            continue;
        if (now - before > longest)
            longest = now - before;
        if (e.eType == nilEvent)
            nils++;
        if (e.eType == penMoveEvent)
            moves++;
    } while (now < until);
    /* To the nearest four or so: a sample of the pen's more or less. */
    p = probeNumber(p, (nils + 2) / 4);
    *p++ = ' ';
    p = probeNumber(p, moves);
    *p++ = ' ';
    p = probeNumber(p, longest);
    *p++ = ' ';
    probeNumber(p, up / 10);
    probe("waited", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Int32 times[4] = { 3, 10, 20, -1 };
    static const Char *const held[4] = { "held 3", "held 10", "held 20", "held forever" };
    static const Char *const moved[4] = { "moved 3", "moved 10", "moved 20", "moved forever" };
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (i = 0; i < 4; i++) {
        ask(held[i], "tap 80 80 after 100", times[i]);
        ask(moved[i], "stroke 40,80 120,100 after 100", times[i]);
    }
    probeEnd();
    return 0;
}
