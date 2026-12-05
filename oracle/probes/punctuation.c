/*
 * Graffiti's punctuation: a tap in the writing area, the punctuation
 * shift, then a tap or a stroke in the letters' half, each stroke taking a
 * second, drawn by the host (oracle/host/record.lua), and the events that
 * come of them, as case:graffiti records them. A tap, which makes no key,
 * then: a tap, a period; a line down, an apostrophe; down and left, a
 * comma; right, a hyphen; up and down, a caret.
 */

#include "probe.h"

static const Char *strokes[] = {
    "tap 50 190", /* tap */
    "tap 50 190", /* tap: . */
    "tap 50 190", /* tap */
    "50,172 50,208", /* down: ' */
    "tap 50 190", /* tap */
    "58,180 44,200", /* down and left: , */
    "tap 50 190", /* tap */
    "35,190 65,190", /* right: - */
    "tap 50 190", /* tap */
    "35,208 50,172 65,208", /* up and down: ^ */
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
        if (StrNCompare(strokes[i], "tap ", 4) == 0) {
            StrCopy(args, strokes[i]);
            StrCat(args, " after ");
            probeNumber(args + StrLen(args), 500 + (Int32)i * APART);
            probe("pen", args, "100");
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
