/*
 * As grfstate, of GrfSetState after GrfSetState: the upper shift set,
 * then nothing, read, before a line up, I; the upper shift set, then
 * caps lock, before a line up, I; caps lock set, then the upper shift,
 * before a line up, I.
 */

#include "probe.h"

static const Char *strokes[] = {
    "50,208 50,172", /* up */
    "50,170 50,210", /* i */
    "50,208 50,172", /* up */
    "50,170 50,210", /* i */
    "50,208 50,172", /* up */
    "50,170 50,210", /* i */
};
#define STROKES (sizeof strokes / sizeof strokes[0])
#define APART 1500

/* Before stroke i, what is set, the first then the second: 1 the upper
   shift, 2 nothing, 3 caps lock. */
static const UInt8 sets[STROKES][2] = { { 1, 2 }, { 0, 0 }, { 1, 3 }, { 0, 0 }, { 3, 1 }, { 0, 0 } };

static void set(UInt8 what)
{
    if (what == 1)
        GrfSetState(false, false, true);
    else if (what == 2)
        GrfSetState(false, false, false);
    else if (what == 3)
        GrfSetState(true, false, false);
}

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
            if (sets[step][0]) {
                set(sets[step][0]);
                StrCopy(args, "set ");
                probeNumber(args + 4, step);
                state(args);
                set(sets[step][1]);
                StrCopy(args, "set again ");
                probeNumber(args + 10, step);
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
