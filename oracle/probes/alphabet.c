/*
 * The Graffiti alphabet: a stroke for each letter not in case:graffiti,
 * each a line through points taking a second, drawn by the host in the
 * letters' half of the writing area (oracle/host/record.lua), and the
 * events that come of them, as case:graffiti records them. Each is a
 * guess at the letter's shape, kept where both references made the
 * letter of it; V is drawn from its right. A line down and left is a
 * return. K is a "<" whose corner is a loop, round clockwise. Q and X are
 * not here: the shapes tried came out as other letters, or as one letter
 * on one reference and another on the other. The last, a "<" with a plain
 * corner, the reference makes a "c" of.
 */

#include "probe.h"

static const Char *strokes[] = {
    "35,208 50,172 65,208", /* a */
    "38,172 38,208 38,172 58,180 40,190 60,199 38,208", /* b */
    "65,175 45,173 37,190 45,206 65,206", /* c */
    "38,172 38,208 38,172 60,182 60,198 38,208", /* d */
    "65,174 42,176 55,190 40,200 65,207", /* e */
    "65,172 38,172 38,208", /* f */
    "65,175 40,176 38,205 63,205 63,190 52,190", /* g */
    "38,172 38,208 38,190 60,190 60,208", /* h */
    "58,172 58,206 40,206 38,198", /* j */
    "35,208 35,172 50,195 65,172 65,208", /* m */
    "50,173 42,175 35,182 33,190 35,198 41,205 50,207 58,205 65,198 67,190 65,182 58,175 50,173 42,175", /* o */
    "38,208 38,172 60,180 38,190", /* p */
    "38,208 38,172 60,180 38,190 62,208", /* r */
    "64,174 40,175 38,186 62,194 60,206 36,207", /* s */
    "35,172 65,172 65,208", /* t */
    "38,172 38,206 62,206 62,172", /* u */
    "72,172 50,208 30,172", /* v */
    "32,172 40,208 50,180 60,208 68,172", /* w */
    "64,172 36,208", /* return */
    "66,170 50,188 42,196 35,196 32,189 36,182 44,182 50,188 66,208", /* k */
    "36,172 58,204 50,208 42,204 64,172", /* y */
    "36,172 64,172 36,208 64,208", /* z */
    "64,172 38,192 64,208", /* < */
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
