/*
 * The system's Set Time called by the probe with times before its hours'
 * list's start of day, late, and none, and with starts of day of 5, 8 and
 * 15: how its list first is, pictured. And with a digit's keyDownEvent put
 * in the event queue, as the Date Book does before it calls: pictured.
 * Cancel tapped but where a key was queued, OK there: what it answers, and
 * the times. Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void shown(const Char *name, UInt8 hours, Int16 startOfDay, Boolean untimed, Char queued)
{
    TimeType start, end;
    EventType event;

    start.hours = hours;
    start.minutes = 0;
    end.hours = hours + 1;
    end.minutes = 0;
    if (queued) {
        MemSet(&event, sizeof event, 0);
        event.eType = keyDownEvent;
        event.data.keyDown.chr = queued;
        EvtAddEventToQueue(&event);
    }
    pictureLater(name, 800);
    probe("pen", queued ? "tap 25 148 after 1300" : "tap 65 148 after 1300", "200");
    number("SelectTimeV33", name, SelectTimeV33(&start, &end, untimed, "Set Time", startOfDay));
    number("start", name, start.hours * 100 + start.minutes);
    number("end", name, end.hours * 100 + end.minutes);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    shown("4 from 8", 4, 8, false, 0);
    shown("21 from 8", 21, 8, false, 0);
    shown("9 from 5", 9, 5, false, 0);
    shown("6 from 5", 6, 5, false, 0);
    shown("16 from 15", 16, 15, false, 0);
    shown("4 from 8, none", 4, 8, true, 0);
    shown("4 queued", 4, 8, false, '4');
    shown("9 queued", 9, 8, false, '9');
    shown("7 queued from 5", 7, 5, false, '7');
    shown("1 queued from 15", 1, 15, false, '1');
    shown("3 queued, none", 9, 8, true, '3');
    picture("after");

    probeEnd();
    return 0;
}
