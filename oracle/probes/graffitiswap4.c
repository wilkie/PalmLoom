/*
 * Graffiti strokes in the other half of the writing area: each of the
 * strokes the alphabet, numbers, capitals, punctuation and other Graffiti
 * probes draw, moved from the letters' half into the numbers' or back,
 * drawn by the host a second each, and the events that come of them, as
 * case:alphabet records them; but four the references read otherwise by
 * where the pen's samples fall, or each otherwise, in the numbers' half:
 * a line down and left then across, a wave up first, a y, and the
 * command stroke; and here a V begun on the writing area's right edge.
 * Part 4 of 4.
 */

#include "probe.h"


static const Char *strokes[] = {
    "122,200 112,208 102,200 102,180 112,172 122,180 122,200 127,208",
    "122,208 102,180 112,172 122,180 102,208 127,200",
    "126,172 98,208",
    "126,172 100,192 126,208",
    "126,174 102,175 100,186 124,194 122,206 98,207",
    "127,172 97,172 127,208 97,208",
    "127,172 97,190 127,208",
    "127,172 100,172 100,208",
    "127,174 104,176 117,190 102,200 127,207",
    "127,175 102,176 100,205 125,205 125,190 114,190",
    "127,175 107,173 99,190 107,206 127,206",
    "127,180 112,172 97,180 97,200 112,208 127,200 127,185",
    "127,180 112,172 97,180 112,190 127,200 112,208 97,200",
    "127,190 97,190",
    "127,208 97,172 127,172",
    "128,170 112,188 104,196 97,196 94,189 98,182 106,182 112,188 128,208",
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
