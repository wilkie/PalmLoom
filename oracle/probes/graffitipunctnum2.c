/*
 * Graffiti strokes after a tap in the numbers' half, the punctuation
 * shift there: each of the strokes the alphabet, numbers, capitals,
 * punctuation and other Graffiti probes draw, moved into the numbers'
 * half where they are not there, each after a tap, and the events that
 * come of them, as case:alphabet records them; but three the
 * references read otherwise than each other or than the edge allows: a
 * stroke like a backquote, a line down and left then across, and any
 * begun on the writing area's right edge. Each part ends before the
 * minute in which the System answers the battery with a key. Part 2
 * of 6.
 */

#include "probe.h"


static const Char *strokes[] = {
    "97,172 127,208 127,172 97,208",
    "97,175 127,175 97,205 127,205",
    "93,175 133,175 113,175 113,208",
    "97,180 112,172 127,180 112,190 97,200 112,208 127,200",
    "97,180 112,172 127,180 127,200 112,208 97,200 97,185",
    "97,185 107,195 117,185 127,195",
    "97,190 112,180 127,190",
    "97,190 127,190",
    "97,190 127,190 97,190",
    "97,190 127,190 112,172 112,208",
    "97,195 107,185 117,195 127,185",
    "97,208 97,172 112,195 127,172 127,208",
    "97,208 112,172 127,208",
    "97,208 112,172 127,208 97,190 127,190",
};
#define STROKES (sizeof strokes / sizeof strokes[0])
#define APART 3000

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType event;
    UInt32 start, until;
    UInt16 i, n = 0;
    Char args[160], *p;
    Boolean handled;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    for (i = 0; i < STROKES; i++) {
        StrCopy(args, "tap 110 190 after ");
        probeNumber(args + StrLen(args), (Int32)i * APART);
        probe("pen", args, "200");
        StrCopy(args, "stroke ");
        StrCat(args, strokes[i]);
        StrCat(args, " after ");
        probeNumber(args + StrLen(args), 500 + (Int32)i * APART);
        probe("pen", args, "1000");
    }
    start = TimGetTicks();
    until = start + (500 + STROKES * APART + 1000) / 10;
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        if (event.eType == nilEvent || event.eType == penMoveEvent)
            continue;
        handled = SysHandleEvent(&event);
        StrCopy(args, "event ");
        probeNumber(args + 6, n++);
        p = probeNumber(probeResult, event.eType);
        *p++ = ' ';
        p = probeNumber(p, handled);
        if (event.eType == keyDownEvent) {
            *p++ = ' ';
            p = probeNumber(p, event.data.keyDown.chr);
            *p++ = ' ';
            p = probeNumber(p, event.data.keyDown.keyCode);
            *p++ = ' ';
            p = probeNumber(p, event.data.keyDown.modifiers);
        }
        probe("event", args, probeResult);
    }

    probeEnd();
    return 0;
}
