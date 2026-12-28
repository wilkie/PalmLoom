/*
 * GrfSetState after a P under the punctuation shift: a tap, a P,
 * GrfSetState of nothing between the P and the next tap, then the tap and
 * a line down, which is an apostrophe where the tap is the shift again,
 * and an i where the P takes it, as in case:graffitiswallow. The events
 * that come of them, as case:graffitipunct3 records them.
 */

#include "probe.h"

static const Char *asked[] = {
    "tap 50 190",
    "stroke 38,208 38,172 60,180 38,190",
    "tap 50 190",
    "stroke 50,172 50,208",
};
#define ASKED (sizeof asked / sizeof asked[0])
#define APART 1500

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType event;
    UInt32 start, until;
    UInt16 i, n = 0;
    Char args[160], *p;
    Boolean handled, set = false;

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
        if (!set && TimGetTicks() >= start + 325) {
            GrfSetState(false, false, false);
            set = true;
        }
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
