/*
 * The days of a month, a program's own DaySelectorType: drawn by the day,
 * the week and the month, in two sizes, with the date chosen in the month
 * shown and in another, and this month, today marked; its days alone drawn
 * for another month; then the pen given it, on a day, before the first and
 * after the last, dragged from day to day, off them, and off and back, and
 * off them all along, by the day, the week and the month. What each call
 * answers, the date chosen after, the event queued, and a picture.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static DaySelectorType days;

static void set(SelectDayType by, Int16 month, Int16 year, Int16 day)
{
    MemSet(&days.selected, sizeof days.selected, 0);
    days.selected.day = day;
    days.selected.month = month;
    days.selected.year = year;
    days.selectDayBy = by;
    days.visibleMonth = month;
    days.visibleYear = year;
    days.visible = true;
}

static void erase(void)
{
    RectangleType all;

    RctSetRectangle(&all, 0, 0, 160, 160);
    WinEraseRectangle(&all, 0);
}

static void drawn(const Char *name)
{
    erase();
    DayDrawDaySelector(&days);
    picture(name);
}

static void chosen(const Char *name)
{
    Char *p = probeNumber(probeResult, days.selected.month);

    *p++ = ' ';
    p = probeNumber(p, days.selected.day);
    *p++ = ' ';
    p = probeNumber(p, days.selected.year);
    *p++ = ' ';
    p = probeNumber(p, days.selected.weekDay);
    *p++ = ' ';
    p = probeNumber(p, days.visibleMonth);
    *p++ = ' ';
    probeNumber(p, days.visibleYear);
    probe("chosen", name, probeResult);
}

/* The pen, and events until it is up and all is quiet, each given to
 * DayHandleEvent. */
static void pen(const Char *name, const Char *stroke, Int16 ms)
{
    EventType e;
    Int16 quiet = 0, i, x, y;
    Boolean down;
    Char *p;

    probeNote(name);
    probeNumber(probeResult, ms);
    probe("pen", stroke, probeResult);
    for (i = 0; i < 400 && quiet < 20; i++) {
        EvtGetEvent(&e, 2);
        EvtGetPen(&x, &y, &down);
        if (e.eType == nilEvent) {
            if (!down)
                quiet++;
            continue;
        }
        quiet = 0;
        if (e.eType == penDownEvent)
            number("DayHandleEvent", name, DayHandleEvent(&days, &e));
        else if (e.eType == daySelectEvent) {
            p = probeNumber(probeResult, e.penDown);
            *p++ = ' ';
            p = probeNumber(p, e.data.daySelect.useThisDate);
            *p++ = ' ';
            p = probeNumber(p, e.screenX);
            *p++ = ' ';
            probeNumber(p, e.screenY);
            probe("daySelectEvent", name, probeResult);
        } else
            SysHandleEvent(&e);
    }
    chosen(name);
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DateTimeType now;
    EventType e;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    RctSetRectangle(&days.bounds, 10, 20, 140, 70);
    set(selectDayByDay, 11, 1998, 12);
    drawn("by day");
    days.visible = false;
    drawn("not visible");
    erase();
    DayDrawDays(&days);
    picture("days, not visible");
    days.visible = true;
    drawn("by day again");
    days.visibleMonth = 2;
    DayDrawDays(&days);
    picture("days of February");
    set(selectDayByWeek, 11, 1998, 12);
    drawn("by week");
    set(selectDayByMonth, 11, 1998, 12);
    drawn("by month");
    TimSecondsToDateTime(TimGetSeconds(), &now);
    set(selectDayByDay, now.month, now.year, 1);
    drawn("this month");
    RctSetRectangle(&days.bounds, 5, 30, 150, 93);
    drawn("larger");
    RctSetRectangle(&days.bounds, 20, 30, 100, 80);
    set(selectDayByWeek, 11, 1998, 30);
    drawn("narrow");

    /* November 1998 begins on a Sunday and May on a Friday. */
    RctSetRectangle(&days.bounds, 10, 20, 140, 70);
    set(selectDayByDay, 5, 1998, 12);
    drawn("May");
    MemSet(&e, sizeof e, 0);
    e.eType = keyDownEvent;
    number("DayHandleEvent", "a key", DayHandleEvent(&days, &e));
    pen("day", "tap 60 45 after 100", 100);
    pen("initials", "tap 60 25 after 100", 100);
    pen("past", "tap 60 95 after 100", 100);
    pen("dragged", "stroke 20,45 120,65 after 100", 400);
    pen("off", "stroke 60,45 60,130 after 100", 400);
    pen("off and back", "stroke 60,45 60,130 100,55 after 100", 600);
    pen("before the first", "tap 20 35 after 100", 100);
    set(selectDayByDay, 5, 1998, 12);
    drawn("May again");
    pen("after the last", "tap 60 85 after 100", 100);
    set(selectDayByWeek, 5, 1998, 12);
    drawn("May by week");
    pen("week", "tap 100 65 after 100", 100);
    pen("weeks", "stroke 20,45 120,65 after 100", 400);
    pen("first week", "tap 140 35 after 100", 100);
    set(selectDayByMonth, 5, 1998, 31);
    drawn("May by month");
    pen("month", "tap 60 45 after 100", 100);
    pen("month before", "tap 20 35 after 100", 100);
    days.visible = false;
    pen("not visible", "tap 60 45 after 100", 100);
    probeEnd();
    return 0;
}
