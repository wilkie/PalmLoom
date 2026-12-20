/*
 * Graffiti strokes after the first of an X, a line down and right in the
 * letters' half, which alone makes nothing: each of the strokes the
 * alphabet, numbers, capitals, punctuation and other Graffiti probes
 * draw, moved into the letters' half where they are not there, each
 * after that line, and the events that come of them, as case:alphabet
 * records them; but two the references read otherwise: a stroke like a
 * backquote and a loop begun up and left. Each part ends before the
 * minute in which the System answers the battery with a key. Part 1 of 6.
 */

#include "probe.h"


static const Char *strokes[] = {
    "38,172 64,172 44,208",
    "38,174 60,174 48,188 60,194 62,202 54,208 38,206",
    "38,178 44,172 56,172 62,178 62,184 38,208 64,208",
    "40,172 40,192 64,192",
    "51,173 44,175 39,182 38,190 39,198 44,205 51,207 58,205 63,198 64,190 63,182 58,175 51,173",
    "60,172 44,182 38,196 44,207 56,207 62,198 56,190 40,194",
    "62,172 40,172 40,188 56,188 62,196 56,206 38,206",
    "62,176 52,172 40,176 42,186 60,196 60,206 50,208 40,204 42,196 60,186 62,178 52,172",
    "62,178 54,172 42,174 38,182 44,190 62,184 62,208",
    "32,172 40,208 50,180 60,208 68,172",
    "35,172 65,172 65,208",
    "35,172 65,190 35,208",
    "35,172 65,208",
    "35,172 65,208 35,208",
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
