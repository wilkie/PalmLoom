/*
 * Graffiti's punctuation, more of it: as case:punctuation, a tap in the
 * writing area, the punctuation shift, then a stroke in the letters'
 * half, each taking a second, drawn by the host (oracle/host/record.lua),
 * and the events that come of them: strokes of other shapes, to see
 * which marks they make, or none.
 */

#include "probe.h"

static const Char *strokes[] = {
    "tap 50 190", /* tap */
    "35,208 65,172", /* up and right */
    "tap 50 190", /* tap */
    "35,172 65,208", /* down and right */
    "tap 50 190", /* tap */
    "50,208 50,172", /* up */
    "tap 50 190", /* tap */
    "65,190 35,190", /* left */
    "tap 50 190", /* tap */
    "60,172 40,190 60,208", /* down-left, down-right: ( */
    "tap 50 190", /* tap */
    "40,172 60,190 40,208", /* down-right, down-left: ) */
    "tap 50 190", /* tap */
    "38,180 50,172 62,180 50,192 50,208", /* a question mark's */
    "tap 50 190", /* tap */
    "40,172 44,208 48,172 52,208", /* down, up, down */
    "tap 50 190", /* tap */
    "35,195 45,185 55,195 65,185", /* a wave */
    "tap 50 190", /* tap */
    "35,175 65,175 35,205 65,205", /* a Z */
    "tap 50 190", /* tap */
    "50,172 50,208 50,172", /* down and up */
    "tap 50 190", /* tap */
    "35,190 65,190 35,190", /* right and left */
    "tap 50 190", /* tap */
    "35,208 50,172 65,208 35,190 65,190", /* an A with its bar */
    "tap 50 190", /* tap */
    "50,208 50,172 65,180", /* up and right, a flag */
    "tap 50 190", /* tap */
    "65,172 35,208 65,208", /* down-left, right */
    "tap 50 190", /* tap */
    "40,172 60,180 40,190 60,200 40,208", /* zigzag down */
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
