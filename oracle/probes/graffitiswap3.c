/*
 * Graffiti strokes in the other half of the writing area: each of the
 * strokes the alphabet, numbers, capitals, punctuation and other Graffiti
 * probes draw, moved from the letters' half into the numbers' or back,
 * drawn by the host a second each, and the events that come of them, as
 * case:alphabet records them; but four the references read otherwise by
 * where the pen's samples fall, or each otherwise, in the numbers' half:
 * a line down and left then across, a wave up first, a y, and the
 * command stroke. Part 3 of 4.
 */

#include "probe.h"


static const Char *strokes[] = {
    "100,208 100,172 122,180 100,190 124,208",
    "102,172 106,208 110,172 114,208",
    "102,172 122,172 122,208 102,208",
    "102,172 122,180 102,190 122,200 102,208",
    "102,172 122,190 102,208",
    "102,208 102,170 132,208 132,170",
    "108,173 101,177 96,184 95,192 97,200 103,206 112,208 120,206 126,200 129,192 127,183 122,176 115,173 108,174 128,173",
    "112,172 102,208",
    "112,172 112,208",
    "112,172 112,208 97,190 127,190",
    "112,172 112,208 112,172",
    "112,173 104,175 97,182 95,190 97,198 103,205 112,207 120,205 127,198 129,190 127,182 120,175 112,173 104,175",
    "112,208 112,172",
    "112,208 112,172 127,180",
    "120,172 120,206 102,206 100,198",
    "120,180 106,200",
    "122,172 102,172 102,208 122,208",
    "122,172 102,180 122,190 102,200 122,208",
    "122,172 102,190 122,208",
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
