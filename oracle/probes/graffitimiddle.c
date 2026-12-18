/*
 * Graffiti strokes begun between the letters' half of the writing area
 * and the numbers', as case:graffiti records their events: a line down,
 * an i in the letters' half and a 1 in the numbers', begun at x 76, 79,
 * 82, 85, 88, 89, 90, 91 and 94; then taps, the punctuation shift, each followed
 * by a line down, an apostrophe in the letters' half, at x 110 in the
 * numbers' half and at 85 between.
 */

#include "probe.h"

static const Char *strokes[] = {
    "76,172 76,208",
    "79,172 79,208",
    "82,172 82,208",
    "85,172 85,208",
    "88,172 88,208",
    "89,172 89,208",
    "90,172 90,208",
    "91,172 91,208",
    "94,172 94,208",
    "tap",
    "110,172 110,208",
    "tap",
    "85,172 85,208",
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
        if (StrCompare(strokes[i], "tap") == 0) {
            StrCopy(args, "tap 50 190 after ");
            probeNumber(args + StrLen(args), 500 + (Int32)i * APART);
            probe("pen", args, "200");
            continue;
        }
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
