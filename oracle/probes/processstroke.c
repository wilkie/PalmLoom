/*
 * GrfProcessStroke of what the pen has drawn on the display, as Alarm Bee
 * asks of each lifting of the pen there: its error, and the keys queued.
 * An i, an L, a backspace and a space, the L again at the right, where the
 * writing area makes numbers; and a tap, then an i, as after a tap in the
 * writing area; and one asked for in upper case.
 */

#include "probe.h"

static void one(const Char *name, const Char *pen, Boolean upper)
{
    EventType event;
    UInt32 until;
    Char *p;

    probe("pen", pen, "1000");
    until = TimGetTicks() + 250;
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 10);
        if (event.eType == penUpEvent) {
            probeNumber(probeResult, GrfProcessStroke(&event.data.penUp.start, &event.data.penUp.end, upper));
            probe("GrfProcessStroke", name, probeResult);
            until = TimGetTicks() + 20;
        } else if (event.eType == keyDownEvent) {
            p = probeNumber(probeResult, event.data.keyDown.chr);
            *p++ = ' ';
            p = probeNumber(p, event.data.keyDown.keyCode);
            *p++ = ' ';
            p = probeNumber(p, event.data.keyDown.modifiers);
            probe("key", name, probeResult);
        }
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    one("i", "stroke 40,60 40,100 after 300", false);
    one("L", "stroke 40,60 40,100 70,100 after 300", false);
    one("back", "stroke 70,80 30,80 after 300", false);
    one("space", "stroke 30,80 70,80 after 300", false);
    one("L, right", "stroke 110,60 110,100 140,100 after 300", false);
    one("i, upper", "stroke 40,60 40,100 after 300", true);
    one("i, lower again", "stroke 40,60 40,100 after 300", false);
    one("tap", "tap 60 80 after 300", false);
    one("tap, again", "tap 60 80 after 300", false);
    one("i, after", "stroke 40,60 40,100 after 300", false);
    probeEnd();
    return 0;
}
