/*
 * The next field's stroke, a line down and back up, and the field
 * before's, a line up and back down, in a shortcut: just after the
 * shortcut stroke, then l and u; and after its l, then u; and lu alone,
 * to tell what is left; then each field stroke by itself. Strokes 1.5 s apart, and the events that come of
 * them, as case:graffitipunct3 records them.
 */

#include "probe.h"

static const Char *asked[] = {
    "stroke 35,190 65,190 50,172 50,208",
    "stroke 50,172 50,208 53,172",
    "stroke 40,172 40,208 60,208",
    "stroke 38,172 38,206 62,206 62,172",
    "stroke 35,190 65,190 50,172 50,208",
    "stroke 40,172 40,208 60,208",
    "stroke 50,172 50,208 53,172",
    "stroke 38,172 38,206 62,206 62,172",
    "stroke 35,190 65,190 50,172 50,208",
    "stroke 50,208 50,172 53,208",
    "stroke 40,172 40,208 60,208",
    "stroke 38,172 38,206 62,206 62,172",
    "stroke 35,190 65,190 50,172 50,208",
    "stroke 40,172 40,208 60,208",
    "stroke 50,208 50,172 53,208",
    "stroke 38,172 38,206 62,206 62,172",
    "stroke 35,190 65,190 50,172 50,208",
    "stroke 40,172 40,208 60,208",
    "stroke 38,172 38,206 62,206 62,172",
    "stroke 50,172 50,208 53,172",
    "stroke 50,208 50,172 53,208",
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
