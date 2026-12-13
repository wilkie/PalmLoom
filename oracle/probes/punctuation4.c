/*
 * Graffiti's punctuation, a fourth round: as case:punctuation, a tap in
 * the writing area, the punctuation shift, then a stroke in the letters'
 * half, each taking a second, drawn by the host (oracle/host/record.lua),
 * and the events that come of them: strokes of shapes not drawn before,
 * loops, a wave, a cross and a mirrored S and Z, to see which marks they
 * make, or none. A wave up first is `punctuation2`'s: read here, the
 * reference's reading of it was not the same on the two ROMs. Up, then
 * down-right, read as a caret, is left out: `punctuation2`'s flag, of the
 * same directions, is a tab, and PalmLoom's table tells strokes only by
 * their directions.
 */

#include "probe.h"

static const Char *strokes[] = {
    "tap 50 190", /* tap */
    "65,180 50,172 35,180 35,200 50,208 65,200 65,185", /* a loop round to the left, from the top right */
    "tap 50 190", /* tap */
    "35,180 50,172 65,180 65,200 50,208 35,200 35,185", /* a loop round to the right, from the top left */
    "tap 50 190", /* tap */
    "35,185 45,195 55,185 65,195", /* a wave, down first */
    "tap 50 190", /* tap */
    "50,172 50,208 35,190 65,190", /* down, then up-left and right: a cross */
    "tap 50 190", /* tap */
    "65,172 35,172 65,208 35,208", /* a Z mirrored */
    "tap 50 190", /* tap */
    "35,180 50,172 65,180 50,190 35,200 50,208 65,200", /* an S mirrored */
    "tap 50 190", /* tap */
    "60,208 40,180 50,172 60,180 40,208 65,200", /* an ampersand */
    "tap 50 190", /* tap */
    "35,208 65,172 50,172 50,208", /* up-right, left, down */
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
