/*
 * 200 calls on the queues of events, keys and the pen in a pseudo-random
 * order, seed 1: events added, and added in the place of their like, in
 * place and not; keys queued; each queue asked after and flushed; and an
 * event taken without waiting. No form is shown. Each record is the step
 * and the numbers asked for; the answer, or the event taken; and whether
 * there is an event, a system event and a key after it.
 */

#include "probe.h"

static UInt32 seed = 1UL;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static Char args[60];
    UInt16 step, i, queued = 0, keys = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    EvtFlushKeyQueue();
    EvtFlushPenQueue();
    for (i = 0; i < 20; i++) {
        EventType e;

        EvtGetEvent(&e, 0);
        if (e.eType == nilEvent)
            break;
    }
    for (step = 0; step < 200; step++) {
        UInt16 call = any(22), kind = any(3), id = any(3), value = any(1000);
        Boolean in = any(2), down = 9;
        Int16 x = -1, y = -1;
        Int32 answer = -9;
        const Char *name;
        Char *p = args;
        EventType e;

        MemSet(&e, sizeof e, 0);
        p = next(p, step);
        p = next(p, kind);
        p = next(p, id);
        p = next(p, value);
        next(p, in);
        /* No queue filled past what it holds. */
        if ((call < 7 && queued >= 8) || (call >= 7 && call < 11 && keys >= 8))
            call = 15;
        switch (call) {
        case 0: case 1: case 2: case 3:
            name = "EvtAddEventToQueue";
            e.eType = (eventsEnum)(firstUserEvent + kind);
            e.data.generic.datum[0] = id;
            e.data.generic.datum[1] = value;
            EvtAddEventToQueue(&e);
            queued++;
            break;
        case 4: case 5: case 6:
            name = "EvtAddUniqueEventToQueue";
            e.eType = (eventsEnum)(firstUserEvent + kind);
            e.data.generic.datum[0] = id;
            e.data.generic.datum[1] = value;
            EvtAddUniqueEventToQueue(&e, id, in);
            queued++;
            break;
        case 7: case 8: case 9: case 10:
            name = "EvtEnqueueKey";
            answer = EvtEnqueueKey('a' + value % 26, in ? value : 0, id == 2 ? shiftKeyMask : 0);
            keys++;
            break;
        case 11:
            name = "EvtFlushKeyQueue";
            answer = EvtFlushKeyQueue();
            keys = 0;
            break;
        case 12:
            name = "EvtFlushPenQueue";
            answer = EvtFlushPenQueue();
            break;
        case 13:
            name = "EvtWakeup";
            answer = EvtWakeup();
            break;
        case 14:
            name = "EvtGetPen";
            EvtGetPen(&x, &y, &down);
            answer = down;
            break;
        default:
            name = "EvtGetEvent";
            EvtGetEvent(&e, 0);
            answer = e.eType;
            if (e.eType >= firstUserEvent) {
                if (queued)
                    queued--;
            } else if (e.eType == keyDownEvent) {
                if (keys)
                    keys--;
            } else if (e.eType == nilEvent && !EvtEventAvail()) {
                queued = 0;
            }
            break;
        }
        p = next(probeResult, answer);
        if (call >= 15 && answer == keyDownEvent) {
            p = next(p, e.data.keyDown.chr);
            p = next(p, e.data.keyDown.keyCode);
            p = next(p, e.data.keyDown.modifiers);
        } else if (call >= 15 && answer >= firstUserEvent) {
            p = next(p, e.data.generic.datum[0]);
            p = next(p, e.data.generic.datum[1]);
        }
        *p++ = '|';
        p = next(p, EvtEventAvail());
        p = next(p, EvtSysEventAvail(in));
        next(p, EvtKeyQueueEmpty());
        probe(name, args, probeResult);
    }
    EvtFlushKeyQueue();
    probeEnd();
    return 0;
}
