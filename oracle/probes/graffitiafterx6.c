/*
 * Graffiti strokes after the first of an X, a line down and right in the
 * letters' half, which alone makes nothing: each of the strokes the
 * alphabet, numbers, capitals, punctuation and other Graffiti probes
 * draw, moved into the letters' half where they are not there, each
 * after that line, and the events that come of them, as case:alphabet
 * records them; but two the references read otherwise: a stroke like a
 * backquote and a loop begun up and left. Each part ends before the
 * minute in which the System answers the battery with a key. Part 6 of 6.
 */

#include "probe.h"


static const Char *strokes[] = {
    "65,174 42,176 55,190 40,200 65,207",
    "65,175 40,176 38,205 63,205 63,190 52,190",
    "65,175 45,173 37,190 45,206 65,206",
    "65,180 50,172 35,180 35,200 50,208 65,200 65,185",
    "65,180 50,172 35,180 50,190 65,200 50,208 35,200",
    "65,190 35,190",
    "65,208 35,172 65,172",
    "66,170 50,188 42,196 35,196 32,189 36,182 44,182 50,188 66,208",
    "70,175 40,205 70,205",
    "72,172 50,208 30,172",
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
