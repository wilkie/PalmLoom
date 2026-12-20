/*
 * Graffiti after the shortcut stroke, a line across and back up left and
 * down in the letters' half: in turn
 *   a tap, then t;
 *   the extended shift, then its x;
 *   a space;
 *   two taps, then m.
 * The strokes drawn by the host a second each, with no field to take
 * them, and the events that come of them, as case:alphabet records them.
 */

#include "probe.h"

static const struct {
    const Char *what;
    Int32 after;
    const Char *lasting;
} acts[] = {
    {"stroke 35,190 65,190 50,172 50,208 after ", 500, "1000"},
    {"tap 50 190 after ", 2000, "200"},
    {"stroke 35,172 65,172 65,208 after ", 2800, "1000"},
    {"stroke 35,190 65,190 50,172 50,208 after ", 5800, "1000"},
    {"stroke 36,172 64,208 after ", 7300, "1000"},
    {"stroke 64,172 36,208 after ", 8800, "1000"},
    {"stroke 35,190 65,190 50,172 50,208 after ", 11800, "1000"},
    {"stroke 35,190 65,190 after ", 13300, "1000"},
    {"stroke 35,190 65,190 50,172 50,208 after ", 16300, "1000"},
    {"tap 50 190 after ", 17800, "200"},
    {"tap 50 190 after ", 18600, "200"},
    {"stroke 35,208 35,172 50,195 65,172 65,208 after ", 19400, "1000"},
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
    until = TimGetTicks() + 23400 / 10;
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
