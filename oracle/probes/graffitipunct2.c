/*
 * Graffiti strokes after a tap in the letters' half, the punctuation
 * shift: each of the strokes the alphabet, numbers, capitals, punctuation
 * and other Graffiti probes draw, where they draw them, each after a tap,
 * and the events that come of them, as case:alphabet records them; but
 * three one reference reads otherwise than the other: a line across and
 * back up left and down, an equals sign on the release ROM; a line down
 * and left then across, a brace once on the debug one; and a stroke like
 * a backquote, the debug one's alone. Each part ends before the minute
 * in which the System answers the battery with a key. Part 2 of 6.
 */

#include "probe.h"


static const Char *strokes[] = {
    "35,172 65,208 65,172 35,208",
    "35,175 65,175 35,205 65,205",
    "35,175 75,175 55,175 55,208",
    "35,180 50,172 65,180 50,190 35,200 50,208 65,200",
    "35,180 50,172 65,180 65,200 50,208 35,200 35,185",
    "35,185 45,195 55,185 65,195",
    "35,190 50,180 65,190",
    "35,190 65,190",
    "35,190 65,190 35,190",
    "35,195 45,185 55,195 65,185",
    "35,208 35,172 50,195 65,172 65,208",
    "35,208 50,172 65,208",
    "35,208 50,172 65,208 35,190 65,190",
    "35,208 65,172",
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
        StrCopy(args, "tap 50 190 after ");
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
