/*
 * Graffiti after the shortcut stroke, a line across and back up left and
 * down in the letters' half: in turn
 *   lu, lunch;
 *   br, breakfast;
 *   ds, the date;
 *   me, meeting;
 *   the shift, then m.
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
    {"stroke 40,172 40,208 60,208 after ", 2000, "1000"},
    {"stroke 38,172 38,206 62,206 62,172 after ", 3500, "1000"},
    {"stroke 35,190 65,190 50,172 50,208 after ", 6500, "1000"},
    {"stroke 38,172 38,208 38,172 58,180 40,190 60,199 38,208 after ", 8000, "1000"},
    {"stroke 38,208 38,172 60,180 38,190 62,208 after ", 9500, "1000"},
    {"stroke 35,190 65,190 50,172 50,208 after ", 12500, "1000"},
    {"stroke 38,172 38,208 38,172 60,182 60,198 38,208 after ", 14000, "1000"},
    {"stroke 64,174 40,175 38,186 62,194 60,206 36,207 after ", 15500, "1000"},
    {"stroke 35,190 65,190 50,172 50,208 after ", 18500, "1000"},
    {"stroke 35,208 35,172 50,195 65,172 65,208 after ", 20000, "1000"},
    {"stroke 65,174 42,176 55,190 40,200 65,207 after ", 21500, "1000"},
    {"stroke 35,190 65,190 50,172 50,208 after ", 24500, "1000"},
    {"stroke 50,208 50,172 after ", 26000, "1000"},
    {"stroke 35,208 35,172 50,195 65,172 65,208 after ", 27500, "1000"},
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
    until = TimGetTicks() + 31500 / 10;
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
