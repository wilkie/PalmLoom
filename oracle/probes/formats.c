/*
 * The date and time formats the preferences choose: the stamps shortcuts
 * put in, in each; SelectTimeV33 in each time format, pictured as it
 * opens and after "7" and "1" are typed, with the times OK gives; then of
 * an end before its start, its start's hour changed; a start of day past
 * the day, and one below it.
 */

#define PICTURE_LATER
#include "alerts.h"
#include "picture.h"

extern Err expand(Char *name, UInt8 *data, UInt16 *length)
    SYS_TRAP(sysTrapGrfGetAndExpandMacro);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void stamp(const Char *name, UInt16 format)
{
    UInt8 data[100];
    UInt16 length = 99;
    Char args[16];

    StrCopy(args, name);
    StrCat(args, " in ");
    probeNumber(args + StrLen(args), format);
    expand((Char *)name, data, &length);
    data[length] = 0;
    probe("GrfGetAndExpandMacro", args, (Char *)data);
}

static void drain(void)
{
    EventType e;
    UInt32 until = TimGetTicks() + 30;

    while (TimGetTicks() < until)
        EvtGetEvent(&e, 5);
}

static void choose(const Char *what, UInt16 from, UInt16 to, Int16 day, const Char *typed)
{
    TimeType start, end;
    Char args[40];

    start.hours = from / 100;
    start.minutes = from % 100;
    end.hours = to / 100;
    end.minutes = to % 100;
    StrCopy(args, what);
    StrCat(args, " opened");
    pictureLater(args, 900);
    StrCopy(args, "type ");
    StrCat(args, typed);
    StrCat(args, " after 1100");
    probe("key", args, "0");
    /* A tap on nothing, for it to ask for an event. */
    probe("pen", "tap 100 148 after 1400", "100");
    StrCopy(args, what);
    StrCat(args, " typed");
    pictureLater(args, 2100);
    probe("pen", "tap 20 147 after 2400", "100");
    number("SelectTimeV33", what, SelectTimeV33(&start, &end, false, "Set Time", day));
    number("start", what, start.hours * 100 + start.minutes);
    number("end", what, end.hours * 100 + end.minutes);
    drain();
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt8 formats[] = {0, 3, 4, 5, 6, 7, 8};
    UInt16 i;
    Char what[16];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    alertsOpen();
    TimSetSeconds(3029529600UL + 15 * 3600UL + 7 * 60);
    for (i = 0; i < 15; i++) {
        PrefSetPreference(prefDateFormat, i);
        stamp("ds", i);
    }
    PrefSetPreference(prefDateFormat, 0);
    for (i = 0; i < 9; i++) {
        PrefSetPreference(prefTimeFormat, i);
        stamp("ts", i);
    }
    for (i = 0; i < sizeof formats; i++) {
        PrefSetPreference(prefTimeFormat, formats[i]);
        StrCopy(what, "format ");
        probeNumber(what + 7, formats[i]);
        choose(what, 1100, 1230, 8, "71");
    }
    PrefSetPreference(prefTimeFormat, 1);
    choose("end first", 1030, 945, 8, "9");
    choose("end at midnight", 1030, 945, 8, "12a");
    choose("late day", 1100, 1200, 30, "9");
    choose("early day", 1100, 1200, -5, "9");
    choose("an odd minute", 2100, 2258, 8, "1000p");
    picture("after");
    alertsClose();
    probeEnd();
    return 0;
}
