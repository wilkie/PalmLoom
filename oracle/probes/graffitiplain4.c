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
 * across. Part 4 of 4.
 */

#include "probe.h"


static const Char *strokes[] = {
    "60,208 40,180 50,172 60,180 40,208 65,200",
    "64,172 36,208",
    "64,172 38,192 64,208",
    "64,174 40,175 38,186 62,194 60,206 36,207",
    "65,172 35,172 65,208 35,208",
    "65,172 35,190 65,208",
    "65,172 38,172 38,208",
    "65,174 42,176 55,190 40,200 65,207",
    "65,175 40,176 38,205 63,205 63,190 52,190",
    "65,175 45,173 37,190 45,206 65,206",
    "65,180 50,172 35,180 35,200 50,208 65,200 65,185",
    "65,180 50,172 35,180 50,190 65,200 50,208 35,200",
    "65,190 35,190",
    "65,208 35,172 65,172",
    "66,170 50,188 42,196 35,196 32,189 36,182 44,182 50,188 66,208",
    "72,172 50,208 30,172",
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
