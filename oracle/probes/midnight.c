/*
 * The clock's day turning under a program: the ticks and the seconds read as
 * each second turns, from ten seconds before midnight to after it; by a loop
 * that only reads the clock, and, set back, waiting in EvtGetEvent for a
 * tenth of a second at a time. A tap and a key due in the seconds after. The
 * loop reads the second it tells of a tick after it turned: read in the
 * moment midnight's interrupt ends, it is once the one between.
 */

#include "probe.h"

static UInt32 set(void)
{
    DateTimeType date;

    TimSecondsToDateTime(TimGetSeconds(), &date);
    date.year = 2004;
    date.month = 2;
    date.day = 28;
    date.hour = 23;
    date.minute = 59;
    date.second = 55;
    TimSetSeconds(TimDateTimeToSeconds(&date));
    return TimDateTimeToSeconds(&date);
}

static void turned(const Char *how, UInt32 from, UInt32 seconds, UInt32 ticks)
{
    Char args[32], result[48];

    StrPrintF(args, "%s %ld", how, seconds - from);
    StrPrintF(result, "%ld", ticks);
    probe("second turned", args, result);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 from, last, now, start;
    EventType event;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    from = set();
    last = TimGetSeconds();
    start = TimGetTicks();
    while (last - from < 12) {
        now = TimGetSeconds();
        if (now != last) {
            UInt32 ticks = TimGetTicks();

            while (TimGetTicks() == ticks)
                ;
            now = TimGetSeconds();
            turned("read", from, now, ticks - start);
            last = now;
        }
    }
    from = set();
    probe("pen", "tap 80 90 after 9450", "200");
    probe("key", "type a after 10500", "100");
    /* To wake at each tenth tick, and none the one a second turns. */
    SysTaskDelay(5);
    last = TimGetSeconds();
    start = TimGetTicks();
    while (last - from < 14) {
        EvtGetEvent(&event, 10 - (TimGetTicks() - start) % 10);
        if (event.eType != nilEvent) {
            probeNumber(probeResult, event.eType);
            probe("event", "", probeResult);
        }
        now = TimGetSeconds();
        if (now != last) {
            turned("waited", from, now, TimGetTicks() - start);
            last = now;
        }
    }
    probeEnd();
    return 0;
}
