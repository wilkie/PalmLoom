/*
 * KeyCurrentState while the first hard button, and each half of the scroll
 * button, is held 300 milliseconds, asked over and over as a game does:
 * every value it gives, and the keys queued for it; then the same with the
 * first button and the upper half masked by KeySetMask. (Buttons 2 to 4 are
 * not pressed: MAME gives their interrupt over and over.)
 */

#include "probe.h"

static void held(const Char *name, const Char *ask)
{
    UInt32 until = TimGetTicks() + 70, was = 0xFFFF, now;
    EventType e;
    Char *p = probeResult;
    UInt16 changes = 0;

    probe("button", ask, "300");
    while (TimGetTicks() < until) {
        now = KeyCurrentState();
        if (now != was && changes++ < 8) {
            p = probeNumber(p, now);
            *p++ = ' ';
        }
        was = now;
    }
    *p++ = '|';
    *p = 0;
    do {
        EvtGetEvent(&e, 0);
        if (e.eType == keyDownEvent && e.data.keyDown.chr != lowBatteryChr) {
            *p++ = ' ';
            p = probeNumber(p, e.data.keyDown.chr);
            *p++ = ' ';
            p = probeNumber(p, e.data.keyDown.modifiers);
        }
    } while (e.eType != nilEvent);
    probe("held", name, probeResult);
}

static void all(const Char *const *names)
{
    held(names[0], "press 1 after 100");
    held(names[1], "press up after 100");
    held(names[2], "press down after 100");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char *const plain[3] = { "1", "up", "down" };
    static const Char *const masked[3] = { "1 masked", "up masked", "down masked" };

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    all(plain);
    KeySetMask(~(keyBitHard1 | keyBitHard2 | keyBitHard3 | keyBitHard4 | keyBitPageUp));
    all(masked);
    KeySetMask(keyBitsAll);
    probeEnd();
    return 0;
}
