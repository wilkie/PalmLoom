/*
 * The pen's queue and Graffiti's points, by the program itself.
 *
 * * As each penUpEvent comes, its stroke read with EvtDequeuePenPoint to
 *   its end, for a tap and drags across, down and slow; one left half read,
 *   one left unread and one let go with EvtFlushNextPenStroke, and the next
 *   read after each.
 * * GrfFlushPoints, GrfAddPoint, GrfGetNumPoints and GrfGetPoint, past the
 *   last point, and as many points added as it takes.
 * * EvtWakeup, then EvtGetEvent of a long wait.
 * * EvtEnableGraffiti off, a stroke and a tap in the writing area, and on
 *   again.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* The points of the stroke, to its end or as many as asked. */
static void points(const Char *name, Int16 most)
{
    PointType at;
    Char *p = probeResult;
    Int16 count = 0;
    UInt16 error = 0;

    *p = 0;
    while (count < most) {
        error |= EvtDequeuePenPoint(&at);
        count++;
        if (p - probeResult < 200) {
            p = probeNumber(p, at.x);
            *p++ = ',';
            p = probeNumber(p, at.y);
            *p++ = ' ';
            *p = 0;
        }
        if (at.x == -1 && at.y == -1)
            break;
    }
    probe("points", name, probeResult);
    number("point count", name, count);
    number("error", name, error);
}

/* Events until the pen is up and all is quiet: 0 the stroke read, 1 half
 * read, 2 unread, 3 let go, 4 every event given to the system and told. */
static void pen(const Char *name, const Char *stroke, Int16 ms, Int16 what)
{
    EventType e;
    Int16 quiet = 0, i, x, y;
    Boolean down;
    Char *p;

    probeNote(name);
    probeNumber(probeResult, ms);
    /* The host moves the pen three times in five ticks: asked for at the
     * same one of the five always, so the points found are the same. */
    while (TimGetTicks() % 5 != 2)
        ;
    probe("pen", stroke, probeResult);
    for (i = 0; i < 400 && quiet < (what == 4 ? 70 : 20); i++) {
        EvtGetEvent(&e, 2);
        if (e.eType == penUpEvent && what < 4) {
            p = probeNumber(probeResult, e.data.penUp.start.x);
            *p++ = ' ';
            p = probeNumber(p, e.data.penUp.start.y);
            *p++ = ' ';
            p = probeNumber(p, e.data.penUp.end.x);
            *p++ = ' ';
            probeNumber(p, e.data.penUp.end.y);
            probe("penUpEvent", name, probeResult);
            if (what == 0)
                points(name, 300);
            else if (what == 1)
                points(name, 3);
            else if (what == 3)
                number("EvtFlushNextPenStroke", name, EvtFlushNextPenStroke());
        }
        if (what == 4 && (e.eType == keyDownEvent || e.eType == penUpEvent
                          || e.eType == penDownEvent)) {
            p = probeNumber(probeResult, e.eType);
            *p++ = ' ';
            probeNumber(p, e.eType == keyDownEvent ? e.data.keyDown.chr : 0);
            probe("event", name, probeResult);
        }
        if (what == 4 && e.eType != nilEvent)
            number("SysHandleEvent", name, SysHandleEvent(&e));
        EvtGetPen(&x, &y, &down);
        if (e.eType != nilEvent)
            quiet = 0;
        else if (!down)
            quiet++;
    }
}

static void store(const Char *name)
{
    UInt16 count = 77, i;
    PointType at;
    Char args[30], *p;

    number("GrfGetNumPoints", name, GrfGetNumPoints(&count));
    number("count", name, count);
    for (i = 0; i <= count && i < 4; i++) {
        StrCopy(args, name);
        p = args + StrLen(args);
        *p++ = ' ';
        probeNumber(p, i);
        at.x = at.y = 55;
        number("GrfGetPoint", args, GrfGetPoint(i, &at));
        p = probeNumber(probeResult, at.x);
        *p++ = ' ';
        probeNumber(p, at.y);
        probe("point", args, probeResult);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    PointType at;
    EventType e;
    UInt32 was;
    UInt16 error, count;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pen("tap", "tap 60 45 after 100", 100, 0);
    pen("across", "stroke 20,40 120,40 after 100", 300, 0);
    pen("down", "stroke 80,20 80,140 after 100", 500, 0);
    pen("slow", "stroke 30,50 40,52 after 100", 400, 0);
    pen("corner", "stroke 30,50 70,50 70,90 after 100", 300, 0);
    pen("half read", "stroke 20,60 120,60 after 100", 300, 1);
    pen("after half", "stroke 40,80 100,80 after 100", 200, 0);
    pen("unread", "stroke 20,60 120,60 after 100", 300, 2);
    pen("after unread", "stroke 40,90 100,90 after 100", 200, 0);
    pen("let go", "stroke 20,60 120,60 after 100", 300, 3);
    pen("after let go", "stroke 40,100 100,100 after 100", 200, 0);

    number("GrfFlushPoints", "first", GrfFlushPoints());
    store("none");
    at.x = 12;
    at.y = 170;
    number("GrfAddPoint", "one", GrfAddPoint(&at));
    at.x = -5;
    at.y = 300;
    number("GrfAddPoint", "two", GrfAddPoint(&at));
    number("GrfAddPoint", "the same", GrfAddPoint(&at));
    store("three");
    error = 0;
    for (count = 0; count < 2000 && !error; count++) {
        at.x = count;
        error = GrfAddPoint(&at);
    }
    number("GrfAddPoint", "full", error);
    store("full");
    number("GrfFlushPoints", "after", GrfFlushPoints());
    store("flushed");

    EvtFlushPenQueue();
    EvtFlushKeyQueue();
    do
        EvtGetEvent(&e, 5);
    while (e.eType != nilEvent);
    was = TimGetTicks();
    number("EvtWakeup", "", EvtWakeup());
    EvtGetEvent(&e, 100);
    number("event", "woken", e.eType);
    number("at once", "woken", TimGetTicks() - was < 10);
    was = TimGetTicks();
    EvtGetEvent(&e, 100);
    number("event", "after", e.eType);
    number("at once", "after", TimGetTicks() - was < 10);

    pen("Graffiti on", "stroke 50,170 50,210 after 100", 1000, 4);
    EvtEnableGraffiti(false);
    pen("Graffiti off", "stroke 50,170 50,210 after 100", 1000, 4);
    pen("off tapped", "tap 50 190 after 100", 100, 4);
    EvtEnableGraffiti(true);
    pen("on again", "stroke 50,170 50,210 after 100", 1000, 4);
    probeEnd();
    return 0;
}
