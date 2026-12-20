/*
 * Graffiti strokes in the other half of the writing area: each of the
 * strokes the alphabet, numbers, capitals, punctuation and other Graffiti
 * probes draw, moved from the letters' half into the numbers' or back,
 * drawn by the host a second each, and the events that come of them, as
 * case:alphabet records them; but four the references read otherwise by
 * where the pen's samples fall, or each otherwise, in the numbers' half:
 * a line down and left then across, a wave up first, a y, and the
 * command stroke. Part 2 of 4.
 */

#include "probe.h"


static const Char *strokes[] = {
    "97,185 107,195 117,185 127,195",
    "97,190 112,180 127,190",
    "97,190 127,190",
    "97,190 127,190 97,190",
    "97,190 127,190 112,172 112,208",
    "97,208 97,172 112,195 127,172 127,208",
    "97,208 112,172 127,208",
    "97,208 112,172 127,208 97,190 127,190",
    "97,208 127,172 97,172",
    "97,208 127,172 112,172 112,208",
    "97,208 127,208 112,172 97,208",
    "98,172 126,172 98,208 126,208",
    "98,172 126,208",
    "100,172 100,206 124,206 124,172",
    "100,172 100,208 100,172 120,180 102,190 122,199 100,208",
    "100,172 100,208 100,172 122,182 122,198 100,208",
    "100,172 100,208 100,190 122,190 122,208",
    "100,180 112,172 124,180 112,192 112,208",
    "100,208 100,172 122,180 100,190",
};
#define STROKES (sizeof strokes / sizeof strokes[0])
#define APART 1500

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
