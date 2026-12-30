/*
 * The Key Manager's globals, which low memory's 0x188 points to: BoulderMan,
 * BombRun and Impactor read the buttons down from the byte at 4 of them and
 * write the long at 0. Their first 24 bytes idle, then with the scroll
 * button's halves and the first hard button each pressed 200 milliseconds
 * (oracle/host/record.lua, "button"): the values the byte takes in the
 * second after, one after another, how often it was not what
 * KeyCurrentState said just before and just after, and the 24 bytes as it
 * is first not nought, the two ticks in them from the tick it is then. The
 * debug ROM stops at a read of low memory.
 */

#include "probe.h"

#define GLOBALS (*(volatile UInt8 **)0x188)

static UInt8 seen[32];

static void press(const Char *name, const Char *ask)
{
    UInt32 kept24[6];
    UInt8 *first = (UInt8 *)kept24;
    UInt16 i, count = 0;
    UInt32 at = 0, until, before, state, differ = 0;
    UInt8 value, last = 0;
    Boolean kept = false;

    probe("button", ask, "200");
    until = TimGetTicks() + 100;
    while (TimGetTicks() < until) {
        before = KeyCurrentState();
        value = GLOBALS[4];
        state = KeyCurrentState();
        if (before == state && value != (UInt8)state)
            differ++;
        if (value && !kept) {
            at = TimGetTicks();
            for (i = 0; i < 24; i++)
                first[i] = GLOBALS[i];
            kept = true;
        }
        if (value != last && count < 32)
            seen[count++] = last = value;
    }
    probeHex(probeResult, seen, count);
    probe("values", name, probeResult);
    probeNumber(probeResult, differ);
    probe("differ", name, probeResult);
    if (kept) {
        *(UInt32 *)first -= at;
        *(UInt32 *)(first + 14) -= at;
        probeHex(probeResult, first, 24);
        probe("down", name, probeResult);
    }
    EvtFlushKeyQueue();
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt8 now[24];
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (i = 0; i < 24; i++)
        now[i] = GLOBALS[i];
    probeHex(probeResult, now, 24);
    probe("idle", "", probeResult);
    press("up", "press up after 100");
    press("down", "press down after 100");
    press("first", "press 1 after 100");
    probeHex(probeResult, (const UInt8 *)GLOBALS, 14);
    probe("idle", "after", probeResult);
    probeEnd();
    return 0;
}
