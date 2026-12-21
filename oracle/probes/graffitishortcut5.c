/*
 * Graffiti's keyboard buttons in a shortcut: the shortcut stroke, a line
 * across and back up left and down in the letters' half, an l, then a tap
 * on the silkscreen's "123", then u, which make "lu" a shortcut's name
 * if the shortcut is still being written. The strokes drawn by the host
 * a second each, the tap 200 ms, with no field to take them, and the
 * events that come of them, as case:alphabet records them; the keyboard's
 * keys kept from SysHandleEvent, as case:silkbuttons keeps them, so that
 * no keyboard opens.
 */

#include "probe.h"

static const struct {
    const Char *what;
    Int32 after;
    const Char *lasting;
} acts[] = {
    {"stroke 35,190 65,190 50,172 50,208 after ", 500, "1000"},
    {"stroke 40,172 40,208 60,208 after ", 2000, "1000"},
    {"tap 124 214 after ", 3500, "200"},
    {"stroke 38,172 38,206 62,206 62,172 after ", 4500, "1000"},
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
    until = TimGetTicks() + 7000 / 10;
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        if (event.eType == nilEvent || event.eType == penMoveEvent)
            continue;
        /* The keyboard's keys kept from SysHandleEvent, so that no
           keyboard opens with no form. */
        if (event.eType == keyDownEvent
            && (event.data.keyDown.chr == vchrKeyboardAlpha
                || event.data.keyDown.chr == vchrKeyboardNumeric))
            handled = false;
        else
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
