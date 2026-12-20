/*
 * Graffiti strokes after the first of an X, a line down and right in the
 * letters' half, which alone makes nothing: each of the strokes the
 * alphabet, numbers, capitals, punctuation and other Graffiti probes
 * draw, moved into the letters' half where they are not there, each
 * after that line, and the events that come of them, as case:alphabet
 * records them; but two the references read otherwise: a stroke like a
 * backquote and a loop begun up and left. Each part ends before the
 * minute in which the System answers the battery with a key. Part 4 of 6.
 */

#include "probe.h"


static const Char *strokes[] = {
    "40,172 44,208 48,172 52,208",
    "40,172 60,172 60,208 40,208",
    "40,172 60,180 40,190 60,200 40,208",
    "40,172 60,190 40,208",
    "40,205 70,175",
    "40,208 40,170 70,208 70,170",
    "46,173 39,177 34,184 33,192 35,200 41,206 50,208 58,206 64,200 67,192 65,183 60,176 53,173 46,174 66,173",
    "50,172 40,208",
    "50,172 50,208",
    "50,172 50,208 35,190 65,190",
    "50,172 50,208 50,172",
    "50,173 42,175 35,182 33,190 35,198 41,205 50,207 58,205 65,198 67,190 65,182 58,175 50,173 42,175",
    "50,208 50,172",
    "50,208 50,172 65,180",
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
        StrCopy(args, "stroke 36,172 64,208 after ");
        probeNumber(args + StrLen(args), (Int32)i * APART);
        probe("pen", args, "1000");
        StrCopy(args, "stroke ");
        StrCat(args, strokes[i]);
        StrCat(args, " after ");
        probeNumber(args + StrLen(args), 1500 + (Int32)i * APART);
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
