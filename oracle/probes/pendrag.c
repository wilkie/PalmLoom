/*
 * The pen dragged over the display: strokes the host draws
 * (oracle/host/record.lua), across in a second, then down and right in
 * half of one, and every event taken, a tick's timeout each. A
 * penMoveEvent comes every second tick while the pen is down, at the point
 * it has reached; where those points fall hangs on the host's frames,
 * which differ between the ROMs, so what is recorded of each stroke is
 * what does not: whether there were moves, each further along the stroke
 * than the last and between where the pen went down and the end, each on
 * the stroke's line, the penUpEvent where the stroke ends and its start
 * where the pen went down, and what other events came.
 */

#include "probe.h"

static Char *field(Char *p, Int32 v)
{
    *p++ = ' ';
    return probeNumber(p, v);
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* The events of one stroke, from (x0, y0) toward (x1, y1), until the pen
 * is lifted. */
static void stroke(const Char *name, Int16 x0, Int16 y0, Int16 x1, Int16 y1)
{
    EventType e;
    Int16 downX = -1, downY = -1, lastX = -1, lastY = -1, moves = 0, others = 0;
    Boolean ordered = true, between = true, online = true;
    UInt32 until = TimGetTicks() + 400;
    Char *p;

    while (TimGetTicks() < until) {
        EvtGetEvent(&e, 1);
        if (e.eType == nilEvent)
            continue;
        if (e.eType == penDownEvent) {
            downX = lastX = e.screenX;
            downY = lastY = e.screenY;
            continue;
        }
        if (e.eType == penMoveEvent) {
            Int16 dx = e.screenX - x0, dy = e.screenY - y0;

            moves++;
            if ((x1 - x0) * (e.screenX - lastX) < 0 || (y1 - y0) * (e.screenY - lastY) < 0)
                ordered = false;
            if ((e.screenX - downX) * (x1 - e.screenX) < 0 || (e.screenY - downY) * (y1 - e.screenY) < 0)
                between = false;
            /* Within two of the line, by the cross product. */
            if ((Int32)dx * (y1 - y0) - (Int32)dy * (x1 - x0) > 2L * ((x1 - x0) + (y1 - y0))
                || (Int32)dy * (x1 - x0) - (Int32)dx * (y1 - y0) > 2L * ((x1 - x0) + (y1 - y0)))
                online = false;
            lastX = e.screenX;
            lastY = e.screenY;
            continue;
        }
        if (e.eType == penUpEvent) {
            number("moved", name, moves > 0);
            number("ordered", name, ordered);
            number("between", name, between);
            number("on its line", name, online);
            p = probeNumber(probeResult, e.screenX);
            p = field(p, e.screenY);
            p = field(p, e.data.penUp.end.x);
            p = field(p, e.data.penUp.end.y);
            probe("up", name, probeResult);
            number("up starts where it went down", name,
                   e.data.penUp.start.x == downX && e.data.penUp.start.y == downY);
            break;
        }
        others++;
    }
    number("other events", name, others);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    probe("pen", "stroke 20,80 140,80 after 500", "1000");
    stroke("across", 20, 80, 140, 80);
    probe("pen", "stroke 30,30 130,130 after 500", "500");
    stroke("down and right", 30, 30, 130, 126);
    probeEnd();
    return 0;
}
