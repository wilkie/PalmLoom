/*
 * Graffiti's shifts with what follows them, in the letters' half but
 * where said: in turn
 *   the shift, a stroke making nothing, then a;
 *   caps lock, a stroke making nothing, then a, then the shift;
 *   the extended shift, then a line down in the numbers' half;
 *   the extended shift, then an A in the numbers' half;
 *   caps lock, a tap, a line down and left, then the shift;
 *   the shortcut stroke, then the command stroke, then a;
 *   the shortcut stroke twice, then a.
 * The strokes drawn by the host a second each, with no field to take
 * them, and the events that come of them, as case:alphabet records them.
 */

#include "probe.h"

static const struct {
    const Char *what;
    Int32 after;
    const Char *lasting;
} acts[] = {
    {"stroke 50,208 50,172 after ", 500, "1000"},
    {"stroke 35,208 65,172 35,172 after ", 2000, "1000"},
    {"stroke 35,208 50,172 65,208 after ", 3500, "1000"},
    {"stroke 50,208 50,172 after ", 6500, "1000"},
    {"stroke 50,208 50,172 after ", 8000, "1000"},
    {"stroke 35,208 65,172 35,172 after ", 9500, "1000"},
    {"stroke 35,208 50,172 65,208 after ", 11000, "1000"},
    {"stroke 50,208 50,172 after ", 12500, "1000"},
    {"stroke 36,172 64,208 after ", 15500, "1000"},
    {"stroke 112,172 112,208 after ", 17000, "1000"},
    {"stroke 36,172 64,208 after ", 20000, "1000"},
    {"stroke 97,208 112,172 127,208 after ", 21500, "1000"},
    {"stroke 50,208 50,172 after ", 24500, "1000"},
    {"stroke 50,208 50,172 after ", 26000, "1000"},
    {"tap 50 190 after ", 27500, "200"},
    {"stroke 64,172 36,208 after ", 28300, "1000"},
    {"stroke 50,208 50,172 after ", 29800, "1000"},
    {"stroke 35,190 65,190 50,172 50,208 after ", 32800, "1000"},
    {"stroke 35,208 65,172 after ", 34300, "1000"},
    {"stroke 35,208 50,172 65,208 after ", 35800, "1000"},
    {"stroke 35,190 65,190 50,172 50,208 after ", 38800, "1000"},
    {"stroke 35,190 65,190 50,172 50,208 after ", 40300, "1000"},
    {"stroke 35,208 50,172 65,208 after ", 41800, "1000"},
};
#define ACTS (sizeof acts / sizeof acts[0])

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType event;
    UInt32 until;
    UInt16 i, n = 0;
    Char args[160], *p;
    Boolean handled;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    for (i = 0; i < ACTS; i++) {
        StrCopy(args, acts[i].what);
        probeNumber(args + StrLen(args), acts[i].after);
        probe("pen", args, acts[i].lasting);
    }
    until = TimGetTicks() + 45800 / 10;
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
