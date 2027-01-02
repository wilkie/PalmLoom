/*
 * EvtFlushPenQueue with the pen down and the program busy until after it is
 * lifted: whether the pen is said to go down again and be lifted, where,
 * and how many times; flushed early, late and as it is lifted, twice, a
 * tap on the display, one on the silkscreen and a stroke.
 */

#include "probe.h"

static Char *at(Char *p, Int16 x, Int16 y)
{
    p = probeNumber(p, x);
    *p++ = ',';
    p = probeNumber(p, y);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void pen(const Char *name, const Char *stroke, Int16 ms, UInt16 first, UInt16 second, UInt16 asks)
{
    static Char told[250];
    EventType e;
    Char *p = told;
    UInt32 began;

    probeNote(name);
    probeNumber(probeResult, ms);
    while (TimGetTicks() % 5 != 2)
        ;
    began = TimGetTicks();
    probe("pen", stroke, probeResult);
    *p = 0;
    while (TimGetTicks() < began + first)
        ;
    EvtFlushPenQueue();
    if (second) {
        while (TimGetTicks() < began + second)
            ;
        EvtFlushPenQueue();
    }
    while (TimGetTicks() < began + asks)
        ;
    while (TimGetTicks() < began + asks + 60) {
        EvtGetEvent(&e, 2);
        if (e.eType != penDownEvent && e.eType != penUpEvent && e.eType != penMoveEvent)
            continue;
        if (p - told < 220) {
            *p++ = e.eType == penDownEvent ? 'D' : e.eType == penUpEvent ? 'U' : 'M';
            p = at(p, e.screenX, e.screenY);
        }
    }
    probe("events", name, told);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char tap[] = "tap 60 45 after 100";
    static const Char silk[] = "tap 14 175 after 100";
    static const Char across[] = "stroke 20,40 120,60 after 100";

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pen("early", tap, 400, 25, 0, 100);
    pen("late", tap, 400, 44, 0, 100);
    pen("lifting", tap, 400, 50, 0, 100);
    pen("lifted", tap, 400, 60, 0, 100);
    pen("twice", tap, 400, 25, 35, 100);
    pen("twice, lifted", tap, 400, 25, 60, 100);
    pen("down still", tap, 600, 25, 0, 40);
    pen("silkscreen", silk, 400, 25, 0, 100);
    pen("stroke", across, 500, 25, 0, 120);
    probeEnd();
    return 0;
}
