/*
 * Where the writing area's keyboard buttons are: the host taps along a row
 * and a column through the letters' half's lower left corner, and along a
 * row and a column through the numbers' half's lower right; the probe's own
 * event loop records each pen lifting, its point on the digitizer, and each
 * key the system then makes, its character, key code and modifiers. Keys
 * are kept from SysHandleEvent, so no keyboard opens; every other event
 * goes to it, so taps that are not on a button are Graffiti's. Last, two
 * taps in the letters' half, a period if the punctuation shift is still on
 * after the last button.
 */

#include "probe.h"

static Int32 when = 1500;

static void ask(Int16 x, Int16 y)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    StrCopy(p, " after ");
    probeNumber(p + 7, when);
    probeNumber(probeResult, 100);
    probe("pen", args, probeResult);
    when += 400;
}

static Char *field(Char *p, Int32 v)
{
    *p++ = ' ';
    return probeNumber(p, v);
}

static const Int16 rowLeft[] = {27, 28, 30, 32, 34, 36, 38, 40, 42, 44, 45, 46, 48};
static const Int16 rowRight[] = {110, 112, 114, 115, 116, 118, 120, 122, 124, 126, 128, 129, 130, 131, 132};
static const Int16 column[] = {200, 202, 204, 206, 207, 208, 209, 210, 211, 212, 214, 216, 218, 219};

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 i;
    UInt32 end;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    for (i = 0; i < sizeof rowLeft / sizeof rowLeft[0]; i++)
        ask(rowLeft[i], 214);
    for (i = 0; i < sizeof column / sizeof column[0]; i++)
        ask(33, column[i]);
    for (i = 0; i < sizeof rowRight / sizeof rowRight[0]; i++)
        ask(rowRight[i], 214);
    for (i = 0; i < sizeof column / sizeof column[0]; i++)
        ask(127, column[i]);
    ask(60, 190);
    ask(60, 190);
    end = TimGetTicks() + (UInt32)(when + 1000) / 10;
    while (TimGetTicks() < end) {
        EventType event;
        Char *p = probeResult;

        EvtGetEvent(&event, 10);
        if (event.eType == penUpEvent) {
            p = probeNumber(p, event.screenX);
            p = field(p, event.screenY);
            probe("up", "", probeResult);
        } else if (event.eType == keyDownEvent) {
            p = probeNumber(p, event.data.keyDown.chr);
            p = field(p, event.data.keyDown.keyCode);
            p = field(p, event.data.keyDown.modifiers);
            probe("key", "", probeResult);
            continue;
        }
        SysHandleEvent(&event);
    }
    probeEnd();
    return 0;
}
