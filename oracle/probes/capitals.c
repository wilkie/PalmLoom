/*
 * Graffiti's shift: strokes the host draws in the letters' half of the
 * writing area, each taking a second (oracle/host/record.lua), and the
 * events that come of them, as case:graffiti records them. A line up is
 * the shift, and makes no key: once, the next letter is a capital, and
 * the one after is not; twice, caps lock, every letter a capital; a third
 * time, neither. The strokes: shift, A, B; shift twice, C, D; shift, A.
 */

#include "probe.h"

static const Char *strokes[] = {
    "50,208 50,172", /* up */
    "35,208 50,172 65,208", /* a */
    "38,172 38,208 38,172 58,180 40,190 60,199 38,208", /* b */
    "50,208 50,172", /* up */
    "50,208 50,172", /* up */
    "65,175 45,173 37,190 45,206 65,206", /* c */
    "38,172 38,208 38,172 60,182 60,198 38,208", /* d */
    "50,208 50,172", /* up */
    "35,208 50,172 65,208", /* a */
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
