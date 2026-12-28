/*
 * What a P after a tap in the writing area, the punctuation shift, leaves
 * behind it. It makes nothing, as an R does; but the tap after it is not
 * the shift again. Taps and strokes 1.5 s apart, and the events that come
 * of them, as case:graffitipunct3 records them: an R then a tap and a
 * line down; a P then a line down with no tap, then a tap and a line; a P
 * then two taps and a line; a P, a tap and a line; a P, a tap in the
 * numbers' half and a line there; and the same all in the numbers' half,
 * then a tap and a line again.
 */

#include "probe.h"

static const Char *asked[] = {
    "tap 50 190",
    "stroke 38,208 38,172 60,180 38,190 62,208",
    "tap 50 190",
    "stroke 50,172 50,208",
    "tap 50 190",
    "stroke 38,208 38,172 60,180 38,190",
    "stroke 50,172 50,208",
    "tap 50 190",
    "stroke 50,172 50,208",
    "tap 50 190",
    "stroke 38,208 38,172 60,180 38,190",
    "tap 50 190",
    "tap 50 190",
    "stroke 50,172 50,208",
    "tap 50 190",
    "stroke 38,208 38,172 60,180 38,190",
    "tap 50 190",
    "stroke 50,172 50,208",
    "tap 50 190",
    "stroke 38,208 38,172 60,180 38,190",
    "tap 110 190",
    "stroke 112,172 112,208",
    "tap 110 190",
    "stroke 100,208 100,172 122,180 100,190",
    "tap 110 190",
    "stroke 112,172 112,208",
    "tap 110 190",
    "stroke 112,172 112,208",
};
#define ASKED (sizeof asked / sizeof asked[0])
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

    for (i = 0; i < ASKED; i++) {
        StrCopy(args, asked[i]);
        StrCat(args, " after ");
        probeNumber(args + StrLen(args), 500 + (Int32)i * APART);
        probe("pen", args, asked[i][0] == 't' ? "200" : "1000");
    }
    start = TimGetTicks();
    until = start + (500 + (Int32)ASKED * APART + 500) / 10;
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
