/*
 * Where the writing area begins and ends: the host taps down a column
 * across its top edge, along a row across each side, and strokes that
 * begin just above and below its top; the probe's own event loop records
 * each pen event's point, whether SysHandleEvent takes it, and after the
 * lifting Graffiti's shift (GrfGetState), a tap in the area turning the
 * punctuation shift on, which is then turned off. Of a stroke, the pen
 * sampled as it moves, whether its point is past the middle only. Keys are recorded and
 * kept from SysHandleEvent.
 */

#include "probe.h"

static Int32 when = 1000;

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
    probe("pen", args, "100");
    when += 400;
}

static void stroke(const Char *points)
{
    Char args[60];

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), when);
    probe("pen", args, "1000");
    when += 1600;
}

static Char *field(Char *p, Int32 v)
{
    *p++ = ' ';
    return probeNumber(p, v);
}

static const Int16 column[] = {156, 158, 159, 160, 161, 162, 163, 164, 165, 166, 168, 170, 172, 176, 180};
static const Int16 left[] = {24, 25, 26, 27, 28, 29, 30, 32};
static const Int16 right[] = {128, 129, 130, 131, 132, 133, 134, 135};

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 i;
    UInt32 end, strokes;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    for (i = 0; i < sizeof column / sizeof column[0]; i++)
        ask(57, column[i]);
    for (i = 0; i < sizeof column / sizeof column[0]; i++)
        ask(110, column[i]);
    for (i = 0; i < sizeof left / sizeof left[0]; i++)
        ask(left[i], 184);
    for (i = 0; i < sizeof right / sizeof right[0]; i++)
        ask(right[i], 184);
    strokes = TimGetTicks() + (UInt32)(when - 200) / 10;
    stroke("50,161 50,200");
    stroke("50,163 50,200");
    stroke("50,166 50,200");
    end = TimGetTicks() + (UInt32)(when + 1000) / 10;
    while (TimGetTicks() < end) {
        EventType event;
        Char *p = probeResult;
        Boolean taken;

        EvtGetEvent(&event, 10);
        if (event.eType == keyDownEvent) {
            p = probeNumber(p, event.data.keyDown.chr);
            p = field(p, event.data.keyDown.modifiers);
            probe("key", "", probeResult);
            continue;
        }
        taken = SysHandleEvent(&event);
        if (event.eType == penDownEvent || event.eType == penUpEvent) {
            p = probeNumber(p, event.screenX);
            p = field(p, TimGetTicks() < strokes ? event.screenY : event.screenY > 180);
            p = field(p, taken);
            if (event.eType == penUpEvent) {
                Boolean caps, nums, autoShift;
                UInt16 shift;

                GrfGetState(&caps, &nums, &shift, &autoShift);
                p = field(p, shift);
                GrfSetState(false, false, false);
            }
            probe(event.eType == penDownEvent ? "down" : "up", "", probeResult);
        }
    }
    probeEnd();
    return 0;
}
