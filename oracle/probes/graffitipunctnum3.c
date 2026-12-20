/*
 * Graffiti strokes after a tap in the numbers' half, the punctuation
 * shift there: each of the strokes the alphabet, numbers, capitals,
 * punctuation and other Graffiti probes draw, moved into the numbers'
 * half where they are not there, each after a tap, and the events that
 * come of them, as case:alphabet records them; but three the
 * references read otherwise than each other or than the edge allows: a
 * stroke like a backquote, a line down and left then across, and any
 * begun on the writing area's right edge. Each part ends before the
 * minute in which the System answers the battery with a key. Part 3
 * of 6.
 */

#include "probe.h"


static const Char *strokes[] = {
    "97,208 127,172",
    "97,208 127,172 97,172",
    "97,208 127,172 112,172 112,208",
    "97,208 127,208 112,172 97,208",
    "98,172 120,204 112,208 104,204 126,172",
    "98,172 126,172 98,208 126,208",
    "98,172 126,208",
    "100,172 100,206 124,206 124,172",
    "100,172 100,208 100,172 120,180 102,190 122,199 100,208",
    "100,172 100,208 100,172 122,182 122,198 100,208",
    "100,172 100,208 100,190 122,190 122,208",
    "100,180 112,172 124,180 112,192 112,208",
    "100,208 100,172 122,180 100,190",
    "100,208 100,172 122,180 100,190 124,208",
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
