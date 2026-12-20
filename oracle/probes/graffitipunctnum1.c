/*
 * Graffiti strokes after a tap in the numbers' half, the punctuation
 * shift there: each of the strokes the alphabet, numbers, capitals,
 * punctuation and other Graffiti probes draw, moved into the numbers'
 * half where they are not there, each after a tap, and the events that
 * come of them, as case:alphabet records them; but three the
 * references read otherwise than each other or than the edge allows: a
 * stroke like a backquote, a line down and left then across, and any
 * begun on the writing area's right edge. Each part ends before the
 * minute in which the System answers the battery with a key. Part 1
 * of 6.
 */

#include "probe.h"


static const Char *strokes[] = {
    "100,172 126,172 106,208",
    "100,174 122,174 110,188 122,194 124,202 116,208 100,206",
    "100,178 106,172 118,172 124,178 124,184 100,208 126,208",
    "102,172 102,192 126,192",
    "113,173 106,175 101,182 100,190 101,198 106,205 113,207 120,205 125,198 126,190 125,182 120,175 113,173",
    "122,172 106,182 100,196 106,207 118,207 124,198 118,190 102,194",
    "124,172 102,172 102,188 118,188 124,196 118,206 100,206",
    "124,176 114,172 102,176 104,186 122,196 122,206 112,208 102,204 104,196 122,186 124,178 114,172",
    "124,178 116,172 104,174 100,182 106,190 124,184 124,208",
    "94,172 102,208 112,180 122,208 130,172",
    "97,172 127,172 127,208",
    "97,172 127,190 97,208",
    "97,172 127,208",
    "97,172 127,208 97,208",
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
        StrCopy(args, "tap 110 190 after ");
        probeNumber(args + StrLen(args), (Int32)i * APART);
        probe("pen", args, "200");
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
