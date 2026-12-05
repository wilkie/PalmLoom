/*
 * Graffiti: strokes the host draws in the silkscreen's writing area, each
 * a line through points taking a second (oracle/host/record.lua), and the
 * events that come of them while the probe waits: each event's type,
 * whether SysHandleEvent takes it, and a key's character, key code and
 * modifiers. Pen moves are not recorded. The strokes: down, down and
 * right, right, left, down and up as a V, down in the numbers' half, and
 * up, down and right, and up as an N.
 */

#include "probe.h"

static const Char *strokes[] = {
    "50,170 50,210",
    "45,170 45,205 70,205",
    "35,190 75,190",
    "75,190 35,190",
    "40,170 55,208 70,170",
    "105,170 105,210",
    "40,208 40,170 70,208 70,170",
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
