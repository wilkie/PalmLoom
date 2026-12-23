/*
 * DateToDays of dates out of range, as ToDo PLUS's of a to-do with no due
 * date, 0xFFFF: year 127 month 15 day 31; months 13 and 0, day 0, the
 * 31st of February, the 31st of December of 2031; each answer, and the
 * date DateDaysToDate makes of it.
 */

#include "probe.h"

static void days(const Char *args, UInt16 word)
{
    DateType date;
    UInt32 d;
    UInt16 back;

    MemMove(&date, &word, 2);
    d = DateToDays(date);
    DateDaysToDate(d, &date);
    MemMove(&back, &date, 2);
    StrPrintF(probeResult, "%ld %x", d, back);
    probe("DateToDays", args, probeResult);
}

#define DATE(y, m, d) ((UInt16)(((y) << 9) | ((m) << 5) | (d)))

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    days("FFFF", 0xFFFF);
    days("1998 month 13 day 1", DATE(94, 13, 1));
    days("1998 month 15 day 31", DATE(94, 15, 31));
    days("1998 month 0 day 1", DATE(94, 0, 1));
    days("1998 month 1 day 0", DATE(94, 1, 0));
    days("1998 February 31", DATE(94, 2, 31));
    days("2031 December 31", DATE(127, 12, 31));
    days("2031 month 15 day 1", DATE(127, 15, 1));
    days("1904 month 0 day 0", DATE(0, 0, 0));
    probeEnd();
    return 0;
}
