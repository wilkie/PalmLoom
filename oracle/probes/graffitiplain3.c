/*
 * Graffiti strokes in the letters' half with no shift before them: each
 * of the strokes the alphabet, numbers, capitals, punctuation and other
 * Graffiti probes draw, moved into the letters' half where they are not
 * there, drawn by the host a second each, and the events that come of
 * them, as case:alphabet records them; but the three that change what
 * the next makes, lines down and right, up, and up and right; a line
 * down and back up, the next field's key where a V of the same
 * directions is a u (case:graffiti); and four the references read
 * otherwise than each other: a line down and right then left, a wave up
 * first, a stroke like a backquote, and a line down and left then
 * across. Part 3 of 4.
 */

#include "probe.h"


static const Char *strokes[] = {
    "38,208 38,172 60,180 38,190 62,208",
    "40,172 44,208 48,172 52,208",
    "40,172 60,172 60,208 40,208",
    "40,172 60,180 40,190 60,200 40,208",
    "40,172 60,190 40,208",
    "40,208 40,170 70,208 70,170",
    "46,173 39,177 34,184 33,192 35,200 41,206 50,208 58,206 64,200 67,192 65,183 60,176 53,173 46,174 66,173",
    "50,172 40,208",
    "50,172 50,208",
    "50,172 50,208 35,190 65,190",
    "50,173 42,175 35,182 33,190 35,198 41,205 50,207 58,205 65,198 67,190 65,182 58,175 50,173 42,175",
    "50,208 50,172 65,180",
    "58,172 58,206 40,206 38,198",
    "58,180 44,200",
    "60,172 40,172 40,208 60,208",
    "60,172 40,180 60,190 40,200 60,208",
    "60,172 40,190 60,208",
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
