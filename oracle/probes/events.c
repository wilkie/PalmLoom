/*
 * The event queue: what a program adds comes back, in what order and how
 * much of it; keys and pen points, as EvtGetEvent makes events of them;
 * and what a nil event is, and how long one takes.
 *
 * * `start`: what is waiting at launch, and the pen.
 * * `queue`: events added, and EvtGetEvent's answers, each whole: the
 *   event's 24 bytes, filled with AA before.
 * * `unique`: EvtAddUniqueEventToQueue, in place and not.
 * * `keys`: keys enqueued, and the events they make.
 * * `pen`: the pen queue's size.
 * * `nil`: a nil event, whole, and the ticks it took to come.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void get(const Char *args, Int32 timeout)
{
    EventType e;

    MemSet(&e, sizeof e, 0xAA);
    EvtGetEvent(&e, timeout);
    probeHex(probeResult, (const UInt8 *)&e, sizeof e);
    probe("got", args, probeResult);
}

/* Takes events until a nil one, at most n. */
static void drain(const Char *name, Int16 n)
{
    EventType e;
    Char args[48];
    Char *p;
    Int16 i;

    for (i = 0; i < n; i++) {
        MemSet(&e, sizeof e, 0xAA);
        EvtGetEvent(&e, 0);
        StrCopy(args, name);
        p = args + StrLen(args);
        *p++ = ' ';
        probeNumber(p, i);
        probeHex(probeResult, (const UInt8 *)&e, sizeof e);
        probe("got", args, probeResult);
        if (e.eType == nilEvent)
            return;
    }
}

static void avail(const Char *when)
{
    number("available", when, EvtEventAvail());
    number("system available", when, EvtSysEventAvail(false));
    number("system available ignoring pen ups", when, EvtSysEventAvail(true));
}

static void made(EventType *e, UInt16 type, UInt8 fill)
{
    MemSet(e, sizeof *e, fill);
    e->eType = type;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType e;
    Int16 i, x, y;
    Boolean down;
    UInt32 before;
    Char args[32];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("start");
    avail("at launch");
    number("keys empty", "at launch", EvtKeyQueueEmpty());
    EvtGetPen(&x, &y, &down);
    number("pen", "x", x);
    number("pen", "y", y);
    number("pen", "down", down);
    drain("at launch", 8);

    probeNote("queue");
    made(&e, firstUserEvent, 0x11);
    EvtAddEventToQueue(&e);
    made(&e, firstUserEvent + 1, 0x22);
    e.penDown = true;
    e.screenX = 12;
    e.screenY = 34;
    EvtAddEventToQueue(&e);
    made(&e, appStopEvent, 0x33);
    EvtAddEventToQueue(&e);
    made(&e, nilEvent, 0x44);
    EvtAddEventToQueue(&e);
    made(&e, firstUserEvent + 2, 0x55);
    EvtAddEventToQueue(&e);
    avail("five added");
    drain("five", 8);
    avail("drained");
    made(&e, frmLoadEvent, 0x66);
    EvtAddEventToQueue(&e);
    EvtCopyEvent(&e, &e);
    {
        EventType from, to;
        made(&from, ctlSelectEvent, 0x77);
        MemSet(&to, sizeof to, 0xAA);
        EvtCopyEvent(&from, &to);
        probeHex(probeResult, (const UInt8 *)&to, sizeof to);
        probe("copied", "ctlSelect", probeResult);
    }
    drain("one more", 4);
    /* The queue holds ten: an eleventh is a fatal error, "Event queue
     * full" [measured, by a run that added eleven]. */
    for (i = 0; i < 10; i++) {
        made(&e, firstUserEvent + 0x10 + i, (UInt8)i);
        EvtAddEventToQueue(&e);
    }
    avail("ten");
    drain("ten", 12);

    probeNote("unique");
    made(&e, firstUserEvent + 3, 0x01);
    EvtAddEventToQueue(&e);
    made(&e, firstUserEvent + 4, 0x02);
    EvtAddEventToQueue(&e);
    made(&e, firstUserEvent + 3, 0x03);
    EvtAddUniqueEventToQueue(&e, 0, false);
    drain("not in place", 6);
    made(&e, firstUserEvent + 3, 0x01);
    EvtAddEventToQueue(&e);
    made(&e, firstUserEvent + 4, 0x02);
    EvtAddEventToQueue(&e);
    made(&e, firstUserEvent + 3, 0x03);
    EvtAddUniqueEventToQueue(&e, 0, true);
    drain("in place", 6);
    made(&e, firstUserEvent + 5, 0x04);
    EvtAddUniqueEventToQueue(&e, 0, true);
    drain("none to replace", 4);

    probeNote("keys");
    number("enqueued", "a", EvtEnqueueKey('a', 0, 0));
    number("keys empty", "one", EvtKeyQueueEmpty());
    avail("a key");
    number("enqueued", "B shifted", EvtEnqueueKey('B', 0, shiftKeyMask));
    number("enqueued", "page up", EvtEnqueueKey(vchrPageUp, 0, commandKeyMask));
    number("enqueued", "key code", EvtEnqueueKey(0x1234, 0x5678, 0x0100));
    made(&e, firstUserEvent + 6, 0x08);
    EvtAddEventToQueue(&e);
    drain("keys", 8);
    number("keys empty", "taken", EvtKeyQueueEmpty());
    for (i = 0; i < 4; i++)
        EvtEnqueueKey('x', 0, 0);
    number("flushed", "four", EvtFlushKeyQueue());
    number("keys empty", "flushed", EvtKeyQueueEmpty());
    drain("after flush", 3);
    number("key queue size", "", (Int32)EvtKeyQueueSize());

    probeNote("pen");
    /* EvtEnqueuePenPoint takes the digitizer's points, which the
     * calibration turns into the screen's: the emulator's calibration, not
     * the system's doing, so not probed. */
    number("pen queue size", "", (Int32)EvtPenQueueSize());

    probeNote("nil");
    for (i = 0; i < 3; i++) {
        static const Int32 timeouts[] = {0, 1, 5};
        /* From a tick's start, so that the probe's own time does not
         * cross into the next as it falls. */
        before = TimGetTicks();
        while (TimGetTicks() == before)
            ;
        before = TimGetTicks();
        StrCopy(args, "timeout ");
        probeNumber(args + StrLen(args), timeouts[i]);
        get(args, timeouts[i]);
        number("ticks", args, (Int32)(TimGetTicks() - before));
    }

    probeEnd();
    return 0;
}
