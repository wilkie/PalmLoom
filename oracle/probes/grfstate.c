/*
 * Graffiti's state as GrfSetState leaves it, and the shift stroke after:
 * strokes the host draws in the letters' half of the writing area, a
 * second each (oracle/host/record.lua), and between them the probe sets
 * the state, and reads it, by GrfGetState: caps lock, num lock, the
 * temporary shift and whether it came of itself. In turn: the upper
 * shift set, a line up, I; nothing set, a line up, I; caps lock set, a
 * line up, I; the upper shift set, I. The events that come of them, as
 * case:capitals records them.
 */

#include "probe.h"

static const Char *strokes[] = {
    "50,208 50,172", /* up */
    "50,170 50,210", /* i */
    "50,208 50,172", /* up */
    "50,170 50,210", /* i */
    "50,208 50,172", /* up */
    "50,170 50,210", /* i */
    "50,170 50,210", /* i */
};
#define STROKES (sizeof strokes / sizeof strokes[0])
#define APART 1500

/* Before stroke i, what is set: 1 the upper shift, 2 nothing, 3 caps lock. */
static const UInt8 sets[STROKES] = { 1, 0, 2, 0, 3, 0, 1 };

static void state(const Char *when)
{
    Boolean caps, num, automatic;
    UInt16 shift;
    Char *p;

    GrfGetState(&caps, &num, &shift, &automatic);
    p = probeNumber(probeResult, caps);
    *p++ = ' ';
    p = probeNumber(p, num);
    *p++ = ' ';
    p = probeNumber(p, shift);
    *p++ = ' ';
    probeNumber(p, automatic);
    probe("state", when, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType event;
    UInt32 start, until, next;
    UInt16 i, n = 0, step = 0;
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
    next = start;
    while (TimGetTicks() < until) {
        /* Just before each stroke, its state read, then set. */
        if (step < STROKES && TimGetTicks() >= next) {
            StrCopy(args, "before ");
            probeNumber(args + 7, step);
            state(args);
            if (sets[step] == 1)
                GrfSetState(false, false, true);
            else if (sets[step] == 2)
                GrfSetState(false, false, false);
            else if (sets[step] == 3)
                GrfSetState(true, false, false);
            if (sets[step]) {
                StrCopy(args, "set ");
                probeNumber(args + 4, step);
                state(args);
            }
            step++;
            next = start + (400 + (UInt32)step * APART) / 10;
        }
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
    state("end");

    probeEnd();
    return 0;
}
