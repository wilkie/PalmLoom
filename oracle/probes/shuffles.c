/*
 * SysQSort and SysInsertionSort of a comparator that answers at random, as
 * games shuffle by: 13 to 60 numbers amid others the same, which the sort
 * runs into past either end. For each, how often the comparator is called,
 * the numbers' places after and how many of those around moved. Then
 * DateToAscii and DateToDOWDMFormat of days and months there are not, as of
 * a date never set, and DayOfWeek and DayOfMonth of years far off.
 */

#include "probe.h"

#define AROUND 60

/* How many, and the seed: twenty the sort runs up to the array's end of, and
 * fourteen it does not. Past that, or its beginning, the device moves
 * memory by less than nothing and does not go on. */
static const UInt16 touching[][2] = {
    { 26, 52 },
    { 32, 95 },
    { 32, 137 },
    { 13, 175 },
    { 40, 327 },
    { 52, 426 },
    { 13, 427 },
    { 52, 447 },
    { 52, 538 },
    { 16, 603 },
    { 40, 656 },
    { 52, 664 },
    { 52, 678 },
    { 16, 694 },
    { 13, 728 },
    { 32, 1026 },
    { 32, 1152 },
    { 26, 1228 },
    { 13, 1316 },
    { 52, 1329 },
    { 13, 0 },
    { 16, 1 },
    { 20, 2 },
    { 26, 3 },
    { 32, 4 },
    { 40, 5 },
    { 52, 6 },
    { 13, 7 },
    { 16, 8 },
    { 20, 9 },
    { 26, 10 },
    { 32, 11 },
    { 40, 12 },
    { 52, 13 },
};

static Int16 all[AROUND * 3];
static UInt32 seed, calls;
static Int16 kinds;

static Int16 any(void *a, void *b, Int32 other)
{
    UInt16 next;

    calls++;
    seed = seed * 1103515245UL + 12345;
    next = (UInt16)(seed >> 16);
    return kinds == 3 ? (Int16)(next % 3) - 1 : (next & 0x40) ? 1 : -1;
}

static void shuffled(UInt16 count, UInt32 from, Boolean quick)
{
    Char name[40];
    Char *p;
    UInt16 i, moved = 0;
    UInt32 hash = 0;

    for (i = 0; i < AROUND * 3; i++)
        all[i] = i;
    seed = from;
    calls = 0;
    if (quick)
        SysQSort(all + AROUND, count, 2, any, 0);
    else
        SysInsertionSort(all + AROUND, count, 2, any, 0);
    StrCopy(name, quick ? "quick " : "insertion ");
    p = probeNumber(name + StrLen(name), count);
    *p++ = ' ';
    p = probeNumber(p, from);
    *p++ = ' ';
    probeNumber(p, kinds);
    for (i = 0; i < AROUND * 3; i++) {
        hash = (hash << 5) + hash + all[i];
        if ((i < AROUND || i >= AROUND + count) && all[i] != i)
            moved++;
    }
    p = probeNumber(probeResult, calls);
    *p++ = ' ';
    p = probeNumber(p, moved);
    *p++ = ' ';
    p = probeNumber(p, hash);
    *p++ = ' ';
    for (i = 0; i < count && i < 20; i++) {
        *p++ = ' ';
        p = probeNumber(p, all[AROUND + i]);
    }
    probe("shuffled", name, probeResult);
}

static void date(UInt8 month, UInt8 day, UInt16 year)
{
    Char name[40], text[40];
    Char *p;
    UInt8 format;

    p = probeNumber(name, month);
    *p++ = '/';
    p = probeNumber(p, day);
    *p++ = '/';
    p = probeNumber(p, year);
    *p++ = ' ';
    for (format = 0; format < 13; format++) {
        /* The name of a month there is none of is whatever is there. */
        if ((month == 0 || month > 12) && format > 6 && format < 12)
            continue;
        probeNumber(p, format);
        MemSet(text, sizeof text, 0);
        DateToAscii(month, day, year, format, text);
        probe("DateToAscii", name, text);
        MemSet(text, sizeof text, 0);
        if (format < 7 && month > 0 && month < 13) {
            DateToDOWDMFormat(month, day, year, format, text);
            probe("DateToDOWDMFormat", name, text);
        }
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    kinds = 2;
    for (i = 0; i < sizeof touching / sizeof touching[0]; i++)
        shuffled(touching[i][0], touching[i][1], true);
    for (i = 0; i < 8; i++)
        shuffled(5 + i * 5, 7 + i, false);
    kinds = 3;
    for (i = 0; i < 12; i++)
        shuffled(13 + i * 3, 100 + i * 7, true);
    date(1, 32, 1998);
    date(2, 31, 1998);
    date(12, 0, 1998);
    date(3, 99, 1998);
    date(3, 4, 0);
    date(3, 4, 1903);
    date(3, 4, 2040);
    for (i = 0; i < 24; i++) {
        static const UInt16 years[] = { 0, 1582, 1899, 1900, 1904, 1999, 2000, 2001, 2099, 2100, 2101, 2400 };
        Char name[30], *p;

        p = probeNumber(name, i % 2 ? 3 : 2);
        *p++ = ' ';
        probeNumber(p, years[i / 2]);
        probeNumber(probeResult, DayOfWeek(i % 2 ? 3 : 2, 1, years[i / 2]));
        probe("DayOfWeek", name, probeResult);
        probeNumber(probeResult, DayOfMonth(i % 2 ? 3 : 2, 17, years[i / 2]));
        probe("DayOfMonth", name, probeResult);
    }
    probeNote("no month");
    date(0, 0, 0);
    date(13, 1, 1998);
    probeEnd();
    return 0;
}
