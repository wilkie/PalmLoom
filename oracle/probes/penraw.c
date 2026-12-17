/*
 * PenGetRawPen with the pen up, and held at (40, 30), (120, 130), (0, 0),
 * (80, 81) and (159, 159):
 * its answer and the point it writes, and that point given to
 * PenRawToScreen; as Galax reads the pen.
 */

#include "probe.h"

static void tap(Coord x, Coord y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    StrCopy(p, " after ");
    probeNumber(p + 7, after);
    probeNumber(probeResult, 1500);
    probe("pen", args, probeResult);
}

static void raw(const Char *when)
{
    PointType point;
    Err err;
    Char *p;

    point.x = 0x5A5A;
    point.y = 0x5A5A;
    err = PenGetRawPen(&point);
    p = probeNumber(probeResult, err);
    *p++ = ' ';
    p = probeNumber(p, point.x);
    *p++ = ' ';
    probeNumber(p, point.y);
    probe("raw", when, probeResult);
    if (err == 0) {
        err = PenRawToScreen(&point);
        p = probeNumber(probeResult, err);
        *p++ = ' ';
        p = probeNumber(p, point.x);
        *p++ = ' ';
        probeNumber(p, point.y);
        probe("to screen", when, probeResult);
    }
}

static void held(const Char *when)
{
    Int16 x, y;
    Boolean down = false;
    UInt32 until = TimGetTicks() + 500;

    while (!down && TimGetTicks() < until)
        EvtGetPen(&x, &y, &down);
    /* Half a second on, the pen still down. */
    until = TimGetTicks() + 50;
    while (TimGetTicks() < until)
        ;
    raw(when);
    while (down)
        EvtGetPen(&x, &y, &down);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    raw("up");
    tap(40, 30, 300);
    held("at 40 30");
    tap(120, 130, 300);
    held("at 120 130");
    tap(0, 0, 300);
    held("at 0 0");
    tap(80, 81, 300);
    held("at 80 81");
    tap(159, 159, 300);
    held("at 159 159");
    raw("up again");
    probeEnd();
    return 0;
}
