/*
 * Dates and times, converted: nothing here reads the clock, whose answer
 * is the day the recording was made.
 *
 * * `to date time`: TimSecondsToDateTime at the ends of its range, at a
 *   leap day, and now and then.
 * * `to seconds`: TimDateTimeToSeconds, and what it makes of a month 13
 *   and a day 0.
 * * `adjust`: TimAdjust over a year's end and below the first second.
 * * `days in month`, `day of week`, `day of month`.
 * * `date`: DateToDays, DateDaysToDate, DateSecondsToDate, DateAdjust.
 * * `ticks`: SysTicksPerSecond.
 */

#include "probe.h"

static Char *hex32(Char *out, UInt32 value)
{
    UInt8 bytes[4];

    bytes[0] = (UInt8)(value >> 24);
    bytes[1] = (UInt8)(value >> 16);
    bytes[2] = (UInt8)(value >> 8);
    bytes[3] = (UInt8)value;
    return probeHex(out, bytes, 4);
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void hex(const Char *function, const Char *args, UInt32 value)
{
    hex32(probeResult, value);
    probe(function, args, probeResult);
}

/* year-month-day hour:minute:second weekday */
static void show(const Char *function, const Char *args, const DateTimeType *t)
{
    Char *p = probeNumber(probeResult, t->year);

    *p++ = '-';
    p = probeNumber(p, t->month);
    *p++ = '-';
    p = probeNumber(p, t->day);
    *p++ = ' ';
    p = probeNumber(p, t->hour);
    *p++ = ':';
    p = probeNumber(p, t->minute);
    *p++ = ':';
    p = probeNumber(p, t->second);
    *p++ = ' ';
    probeNumber(p, t->weekDay);
    probe(function, args, probeResult);
}

static void fromSeconds(const Char *args, UInt32 seconds)
{
    DateTimeType t;

    MemSet(&t, sizeof t, 0x55);
    TimSecondsToDateTime(seconds, &t);
    show("to date time", args, &t);
}

static void set(DateTimeType *t, Int16 year, Int16 month, Int16 day, Int16 hour, Int16 minute, Int16 second)
{
    t->year = year;
    t->month = month;
    t->day = day;
    t->hour = hour;
    t->minute = minute;
    t->second = second;
    t->weekDay = 0;
}

static void toSeconds(const Char *args, Int16 year, Int16 month, Int16 day, Int16 hour, Int16 minute,
                      Int16 second)
{
    DateTimeType t;

    set(&t, year, month, day, hour, minute, second);
    hex("to seconds", args, TimDateTimeToSeconds(&t));
}

static void adjust(const Char *args, Int16 year, Int16 month, Int16 day, Int16 hour, Int16 minute,
                   Int16 second, Int32 by)
{
    DateTimeType t;

    set(&t, year, month, day, hour, minute, second);
    TimAdjust(&t, by);
    show("adjust", args, &t);
}

static void showDate(const Char *function, const Char *args, DateType date)
{
    Char *p = probeNumber(probeResult, date.year + 1904);

    *p++ = '-';
    p = probeNumber(p, date.month);
    *p++ = '-';
    probeNumber(p, date.day);
    probe(function, args, probeResult);
}

static DateType date(UInt16 year, UInt16 month, UInt16 day)
{
    DateType d;

    d.year = year - 1904;
    d.month = month;
    d.day = day;
    return d;
}

static void daysToDate(const Char *args, UInt32 days)
{
    DateType d = date(1999, 9, 9);

    DateDaysToDate(days, &d);
    showDate("date", args, d);
}

static void dateAdjust(const Char *args, UInt16 year, UInt16 month, UInt16 day, Int32 by)
{
    DateType d = date(year, month, day);

    DateAdjust(&d, by);
    showDate("date", args, d);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 month;
    Char *p;
    DateType d;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("to date time");
    fromSeconds("0", 0);
    fromSeconds("1", 1);
    fromSeconds("86399", 86399L);
    fromSeconds("86400", 86400L);
    fromSeconds("the last of February 1904", 59L * 86400L);
    fromSeconds("the first of March 1904", 60L * 86400L);
    fromSeconds("the end of 1904", 366L * 86400L - 1);
    fromSeconds("3034540800", 3034540800UL);
    fromSeconds("2026-01-01", 3850070400UL);
    fromSeconds("7FFFFFFF", 0x7FFFFFFFUL);
    fromSeconds("80000000", 0x80000000UL);
    fromSeconds("FFFFFFFF", 0xFFFFFFFFUL);

    probeNote("to seconds");
    toSeconds("1904-1-1 0:0:0", 1904, 1, 1, 0, 0, 0);
    toSeconds("1904-1-1 0:0:1", 1904, 1, 1, 0, 0, 1);
    toSeconds("1904-3-1 0:0:0", 1904, 3, 1, 0, 0, 0);
    toSeconds("1905-1-1 0:0:0", 1905, 1, 1, 0, 0, 0);
    toSeconds("2000-2-29 12:34:56", 2000, 2, 29, 12, 34, 56);
    toSeconds("2026-1-1 0:0:0", 2026, 1, 1, 0, 0, 0);
    toSeconds("2040-2-6 6:28:15", 2040, 2, 6, 6, 28, 15);
    toSeconds("2001-13-1 0:0:0", 2001, 13, 1, 0, 0, 0);
    toSeconds("2001-1-0 0:0:0", 2001, 1, 0, 0, 0, 0);
    toSeconds("2001-1-1 24:60:60", 2001, 1, 1, 24, 60, 60);
    toSeconds("1903-12-31 0:0:0", 1903, 12, 31, 0, 0, 0);

    probeNote("adjust");
    adjust("1999-12-31 23:59:59, 1", 1999, 12, 31, 23, 59, 59, 1);
    adjust("2000-2-28 12:0:0, 86400", 2000, 2, 28, 12, 0, 0, 86400L);
    adjust("2000-3-1 0:0:0, -1", 2000, 3, 1, 0, 0, 0, -1);
    adjust("1904-1-1 0:0:0, -1", 1904, 1, 1, 0, 0, 0, -1);
    adjust("2001-1-1 0:0:0, 0", 2001, 1, 1, 0, 0, 0, 0);

    probeNote("days in month");
    p = probeResult;
    for (month = 1; month <= 12; month++) {
        p = probeNumber(p, DaysInMonth(month, 2026));
        *p++ = ' ';
    }
    p[-1] = 0;
    probe("days in month", "2026, each", probeResult);
    number("days in month", "2, 1904", DaysInMonth(2, 1904));
    number("days in month", "2, 1900", DaysInMonth(2, 1900));
    number("days in month", "2, 2000", DaysInMonth(2, 2000));
    number("days in month", "2, 2001", DaysInMonth(2, 2001));
    number("days in month", "2, 2100", DaysInMonth(2, 2100));

    probeNote("day of week");
    number("day of week", "1904-1-1", DayOfWeek(1, 1, 1904));
    number("day of week", "2000-2-29", DayOfWeek(2, 29, 2000));
    number("day of week", "2026-1-1", DayOfWeek(1, 1, 2026));
    number("day of week", "2031-12-31", DayOfWeek(12, 31, 2031));
    number("day of month", "2026-1-1", DayOfMonth(1, 1, 2026));
    number("day of month", "2026-1-8", DayOfMonth(1, 8, 2026));
    number("day of month", "2026-1-29", DayOfMonth(1, 29, 2026));
    number("day of month", "2026-2-28", DayOfMonth(2, 28, 2026));

    probeNote("date");
    number("date", "to days, 1904-1-1", (Int32)DateToDays(date(1904, 1, 1)));
    number("date", "to days, 1904-3-1", (Int32)DateToDays(date(1904, 3, 1)));
    number("date", "to days, 1905-1-1", (Int32)DateToDays(date(1905, 1, 1)));
    number("date", "to days, 2026-1-1", (Int32)DateToDays(date(2026, 1, 1)));
    number("date", "to days, 2031-12-31", (Int32)DateToDays(date(2031, 12, 31)));
    daysToDate("from days, 0", 0);
    daysToDate("from days, 59", 59);
    daysToDate("from days, 60", 60);
    daysToDate("from days, 366", 366);
    daysToDate("from days, 44560", 44560L);
    daysToDate("from days, 46751", 46751L);
    daysToDate("from days, 46752", 46752L);
    d = date(1999, 9, 9);
    DateSecondsToDate(3850070400UL, &d);
    showDate("date", "from seconds, 2026-01-01", d);
    d = date(1999, 9, 9);
    DateSecondsToDate(0xFFFFFFFFUL, &d);
    showDate("date", "from seconds, FFFFFFFF", d);
    dateAdjust("adjust 2026-1-31, 1", 2026, 1, 31, 1);
    dateAdjust("adjust 2024-2-28, 2", 2024, 2, 28, 2);
    dateAdjust("adjust 2026-1-1, -1", 2026, 1, 1, -1);
    dateAdjust("adjust 1904-1-1, -1", 1904, 1, 1, -1);
    dateAdjust("adjust 2031-12-31, 1", 2031, 12, 31, 1);

    probeNote("ticks");
    number("ticks", "per second", SysTicksPerSecond());

    probeEnd();
    return 0;
}
