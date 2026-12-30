/*
 * The strokes of case:graffitiplain1 to case:graffitiplain4, each drawn by
 * the host in SPEED milliseconds, a string of digits, and the keys that
 * come of them: after how many times the pen went down, the character and
 * modifiers. The second half of them with SECOND, or else the first.
 * With NUMBERS_HALF they are drawn 62 to the right, in the numbers' half;
 * with SHIFTED each comes after a tap, the punctuation shift.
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
    "35,172 65,208 65,172 35,208",
    "35,175 65,175 35,205 65,205",
    "35,175 75,175 55,175 55,208",
    "35,180 50,172 65,180 50,190 35,200 50,208 65,200",
    "35,180 50,172 65,180 65,200 50,208 35,200 35,185",
    "35,185 45,195 55,185 65,195",
    "35,190 50,180 65,190",
    "35,190 65,190",
    "35,190 65,190 35,190",
    "35,190 65,190 50,172 50,208",
    "35,208 35,172 50,195 65,172 65,208",
    "35,208 50,172 65,208",
    "35,208 50,172 65,208 35,190 65,190",
    "35,208 65,172 35,172",
    "35,208 65,172 50,172 50,208",
    "35,208 65,208 50,172 35,208",
    "36,172 58,204 50,208 42,204 64,172",
    "36,172 64,172 36,208 64,208",
    "38,172 38,206 62,206 62,172",
    "38,172 38,208 38,172 58,180 40,190 60,199 38,208",
    "38,172 38,208 38,172 60,182 60,198 38,208",
    "38,172 38,208 38,190 60,190 60,208",
    "38,180 50,172 62,180 50,192 50,208",
    "38,208 38,172 60,180 38,190",
    "38,208 38,172 60,180 38,190 62,208",
    "40,172 44,208 48,172 52,208",
    "40,172 60,172 60,208 40,208",
    "40,172 60,180 40,190 60,200 40,208",
    "40,172 60,190 40,208",
    "40,208 40,170 70,208 70,170",
    "46,173 39,177 34,184 33,192 35,200 41,206 50,208 58,206 64,200 67,192 65,183 60,176 53,173 46,174 66,173",
    "50,172 40,208",
    "50,172 50,208",
    "50,172 50,208 35,190 65,190",
    "50,173 42,175 35,182 33,190 35,198 41,205 50,207 58,205 65,198 67,190 65,182 58,175 50,173 42,175",
    "50,208 50,172 65,180",
    "58,172 58,206 40,206 38,198",
    "58,180 44,200",
    "60,172 40,172 40,208 60,208",
    "60,172 40,180 60,190 40,200 60,208",
    "60,172 40,190 60,208",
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
#define HALF ((STROKES + 1) / 2)
#define APART 1000

static Char *points(Char *to, const Char *from)
{
    Int16 value = 0;
    Boolean across = true;

    for (;; from++) {
        if (*from >= '0' && *from <= '9') {
            value = value * 10 + (*from - '0');
            continue;
        }
#ifdef NUMBERS_HALF
        if (across)
            value = value > 70 ? 132 : value + 62;
#endif
        to = probeNumber(to, value);
        value = 0;
        across = !across;
        *to++ = *from;
        if (!*from)
            return to - 1;
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType event;
    UInt32 until;
    UInt16 i, first = 0, last = HALF, downs = 0;
    Char args[200], *p;
#ifdef SHIFTED
    Char tap[40];
#endif

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

#ifdef SECOND
    first = HALF;
    last = STROKES;
#endif
    for (i = first; i < last; i++) {
        StrCopy(args, "stroke ");
        points(args + 7, strokes[i]);
        StrCat(args, " after ");
#ifdef SHIFTED
        StrCopy(tap, "tap 50 190 after ");
        probeNumber(tap + StrLen(tap), 500 + (Int32)(i - first) * APART);
        probe("pen", tap, "100");
        probeNumber(args + StrLen(args), 800 + (Int32)(i - first) * APART);
#else
        probeNumber(args + StrLen(args), 500 + (Int32)(i - first) * APART);
#endif
        probe("pen", args, SPEED);
    }
    until = TimGetTicks() + (500 + HALF * APART + 1000) / 10;
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        SysHandleEvent(&event);
        if (event.eType == penDownEvent)
            downs++;
        if (event.eType != keyDownEvent)
            continue;
        StrCopy(args, "down ");
        probeNumber(args + 5, downs);
        p = probeNumber(probeResult, event.data.keyDown.chr);
        *p++ = ' ';
        probeNumber(p, event.data.keyDown.modifiers);
        probe("key", args, probeResult);
    }

    probeEnd();
    return 0;
}
