/*
 * The system's Set Time and Set Date written over: in each, called by the
 * probe, an i written, the page keys pressed, and the punctuation shift
 * tapped twice, each pictured; then the first hard button: what it answers,
 * the picture after, and the events left queued, by type and a key's
 * character. Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void later(const Char *name, const Char *what, UInt32 after)
{
    Char label[32];

    StrCopy(label, name);
    StrCat(label, " ");
    StrCat(label, what);
    pictureLater(label, after);
}

static void ask(const Char *name)
{
    later(name, "drawn", 1500);
    probe("pen", "stroke 50,172 50,208 after 2000", "1000");
    later(name, "i", 4000);
    probe("button", "press up after 4500", "200");
    later(name, "up", 5500);
    probe("button", "press down after 6000", "200");
    later(name, "down", 7000);
    probe("pen", "tap 50 190 after 7500", "200");
    later(name, "tapped", 8500);
    probe("pen", "tap 50 190 after 9000", "200");
    later(name, "tapped again", 10000);
    probe("button", "press 1 after 10500", "200");
}

static void left(const Char *name)
{
    UInt32 end = TimGetTicks() + 50;
    EventType event;

    while (TimGetTicks() < end) {
        EvtGetEvent(&event, 10);
        if (event.eType == nilEvent)
            continue;
        if (event.eType == keyDownEvent)
            number("key", name, event.data.keyDown.chr);
        else
            number("event", name, event.eType);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    TimeType start, end;
    Int16 month = 1, day = 15, year = 1998;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    start.hours = 11;
    start.minutes = 0;
    end.hours = 12;
    end.minutes = 0;
    ask("time");
    number("SelectTimeV33", "", SelectTimeV33(&start, &end, false, "Set Time", 8));
    picture("time ended");
    number("start", "", start.hours * 100 + start.minutes);
    left("time");

    ask("day");
    number("SelectDay", "", SelectDay(selectDayByDay, &month, &day, &year, "Set Date"));
    picture("day ended");
    number("day", "", month * 100 + day);
    left("day");

    probeEnd();
    return 0;
}
