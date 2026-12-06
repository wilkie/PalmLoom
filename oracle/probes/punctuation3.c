/*
 * Graffiti's punctuation, more of it again: as case:punctuation, a tap
 * in the writing area, the punctuation shift, then a stroke in the
 * letters' half, each taking a second, drawn by the host (oracle/host/record.lua),
 * and the events that come of them: strokes of other shapes, to see
 * which marks they make, or none. Down, up and down on one line is not
 * among them: the reference makes it an apostrophe, where the same
 * directions apart, in case:punctuation2, are a number sign, which
 * PalmLoom's table of directions cannot tell apart.
 */

#include "probe.h"

static const Char *strokes[] = {
    "tap 50 190", /* tap */
    "65,172 35,190 65,208", /* a < */
    "tap 50 190", /* tap */
    "35,172 65,190 35,208", /* a > */
    "tap 50 190", /* tap */
    "60,172 40,172 40,208 60,208", /* a [ */
    "tap 50 190", /* tap */
    "40,172 60,172 60,208 40,208", /* a ] */
    "tap 50 190", /* tap */
    "60,172 40,180 60,190 40,200 60,208", /* zigzag down, left first */
    "tap 50 190", /* tap */
    "35,208 65,172 35,172", /* up-right, left */
    "tap 50 190", /* tap */
    "35,172 65,208 35,208", /* down-right, left */
    "tap 50 190", /* tap */
    "65,208 35,172 65,172", /* up-left, right */
    "tap 50 190", /* tap */
    "35,190 65,190 50,172 50,208", /* right, then up and down */
    "tap 50 190", /* tap */
    "35,172 65,208 65,172 35,208", /* an hourglass */
    "tap 50 190", /* tap */
    "65,180 50,172 35,180 50,190 65,200 50,208 35,200", /* an S */
    "tap 50 190", /* tap */
    "35,190 50,180 65,190", /* a hump */
    "tap 50 190", /* tap */
    "50,172 40,208", /* down, leaning left */
    "tap 50 190", /* tap */
    "35,208 65,208 50,172 35,208", /* a triangle */
    "tap 50 190", /* tap */
    "60,200 50,208 40,200 40,180 50,172 60,180 60,200 65,208", /* an a with a tail */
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
