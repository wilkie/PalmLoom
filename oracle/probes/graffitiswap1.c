/*
 * Graffiti strokes in the other half of the writing area: each of the
 * strokes the alphabet, numbers, capitals, punctuation and other Graffiti
 * probes draw, moved from the letters' half into the numbers' or back,
 * drawn by the host a second each, and the events that come of them, as
 * case:alphabet records them; but four the references read otherwise by
 * where the pen's samples fall, or each otherwise, in the numbers' half:
 * a line down and left then across, a wave up first, a y, and the
 * command stroke. Part 1 of 4.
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
    "94,172 102,208 112,180 122,208 130,172",
    "97,172 127,172 127,208",
    "97,172 127,190 97,208",
    "97,172 127,208",
    "97,172 127,208 97,208",
    "97,172 127,208 127,172 97,208",
    "97,175 127,175 97,205 127,205",
    "93,175 133,175 113,175 113,208",
    "97,180 112,172 127,180 112,190 97,200 112,208 127,200",
    "97,180 112,172 127,180 127,200 112,208 97,200 97,185",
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
