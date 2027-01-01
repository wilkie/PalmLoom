/*
 * EvtFlushPenQueue with the pen down: at the penDownEvent, at every one, at
 * a penMoveEvent, at the penUpEvent, after a while of the program busy, and
 * with the pen held still; strokes over the display and in the writing
 * area, whose points EvtDequeuePenPoint reads too. The events that come, by
 * what they are and where.
 */

#include "probe.h"

enum { NEVER, DOWN, DOWNS, MOVE, UP, BUSY };

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Char *at(Char *p, Int16 x, Int16 y)
{
    p = probeNumber(p, x);
    *p++ = ',';
    p = probeNumber(p, y);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void pen(const Char *name, const Char *stroke, Int16 ms, Int16 when, Boolean read)
{
    static Char told[250];
    EventType e;
    Char *p = told;
    UInt32 began;
    Int16 x, y, moves = 0, flushed = 0, count;
    Boolean down;
    PointType point;

    probeNote(name);
    probeNumber(probeResult, ms);
    while (TimGetTicks() % 5 != 2)
        ;
    began = TimGetTicks();
    probe("pen", stroke, probeResult);
    *p = 0;
    if (when == BUSY) {
        while (TimGetTicks() < began + 40)
            ;
        EvtFlushPenQueue();
    }
    while (TimGetTicks() < began + 150) {
        EvtGetEvent(&e, 2);
        if (e.eType != penDownEvent && e.eType != penUpEvent && e.eType != penMoveEvent)
            continue;
        if (p - told < 220) {
            *p++ = e.eType == penDownEvent ? 'D' : e.eType == penUpEvent ? 'U' : 'M';
            p = at(p, e.screenX, e.screenY);
        }
        moves += e.eType == penMoveEvent;
        if ((when == DOWN && e.eType == penDownEvent && !flushed)
            || (when == DOWNS && e.eType == penDownEvent)
            || (when == MOVE && e.eType == penMoveEvent && moves == 2)
            || (when == UP && e.eType == penUpEvent)) {
            number("EvtFlushPenQueue", name, EvtFlushPenQueue());
            flushed++;
        }
        if (read && e.eType == penUpEvent) {
            *p++ = '[';
            count = 0;
            do {
                EvtDequeuePenPoint(&point);
                if (p - told < 220)
                    p = at(p, point.x, point.y);
            } while (point.x != -1 && ++count < 60);
            *p++ = ']';
            *p = 0;
        }
    }
    probe("events", name, told);
    EvtGetPen(&x, &y, &down);
    at(probeResult, x, y);
    probe("EvtGetPen", name, probeResult);
    number("down", name, down);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char across[] = "stroke 20,40 120,60 after 100";
    static const Char writing[] = "stroke 50,175 60,205 after 100";
    static const Char tap[] = "tap 60 45 after 100";

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pen("across", across, 500, NEVER, true);
    pen("across, at the down", across, 500, DOWN, true);
    pen("across, at every down", across, 500, DOWNS, false);
    pen("across, at a move", across, 500, MOVE, true);
    pen("across, at the up", across, 500, UP, false);
    pen("across, busy", across, 700, BUSY, true);
    pen("across after", across, 300, NEVER, true);
    pen("tap", tap, 500, NEVER, true);
    pen("tap, at the down", tap, 500, DOWN, true);
    pen("tap, at every down", tap, 200, DOWNS, false);
    pen("tap, busy", tap, 700, BUSY, true);
    pen("tap, busy, lifted", tap, 100, BUSY, true);
    pen("writing", writing, 500, NEVER, true);
    pen("writing, at the down", writing, 500, DOWN, true);
    pen("writing, at every down", writing, 500, DOWNS, false);
    pen("writing, at a move", writing, 500, MOVE, true);
    pen("writing, at the up", writing, 500, UP, false);
    pen("writing, busy", writing, 700, BUSY, true);
    pen("writing tapped, at the down", "tap 70 190 after 100", 500, DOWN, true);
    pen("after", tap, 200, NEVER, true);
    pen("across 310", across, 310, DOWNS, false);
    pen("across 420", across, 420, DOWNS, false);
    pen("across 630", across, 630, DOWNS, false);
    pen("writing 310", writing, 310, DOWNS, false);
    pen("writing 420", writing, 420, DOWNS, false);
    pen("writing 640", writing, 640, DOWNS, false);
    pen("writing 750", writing, 750, DOWNS, false);
    pen("tap 110", tap, 110, DOWNS, false);
    pen("tap 330", tap, 330, DOWNS, false);
    pen("tap 440", tap, 440, DOWNS, false);
    probeEnd();
    return 0;
}
