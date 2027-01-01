/*
 * A program of the collection with other formats set, dates and times as in
 * Europe, a decimal comma, weeks from Monday, and the clock at the end of
 * 28 February 2004: run, tapped, left by Applications, and run again on
 * what it saved.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void later(const Char *name, const Char *state, Int32 after)
{
    Char args[48];

    StrCopy(args, name);
    StrCat(args, state);
    pictureLater(args, after);
}

static void run(UInt16 card, LocalID id, const Char *name, UInt16 time)
{
    UInt32 result = 0;
    Err err;

    probeNote(name);
    if (time == 1) {
        later(name, " first", 2500);
        probe("pen", "tap 80 90 after 3000", "200");
        later(name, " tapped", 4500);
        probe("pen", "tap 20 150 after 5000", "200");
        later(name, " lower", 6500);
        probe("pen", "tap 14 206 after 7000", "200");
        probe("pen", "tap 20 22 after 7800", "200");
        later(name, " menu", 9000);
        probe("pen", "tap 14 175 after 9500", "200");
        probe("pen", "tap 14 175 after 10500", "200");
    } else {
        later(name, " again", 2500);
        probe("pen", "tap 80 40 after 3000", "200");
        later(name, " upper", 4500);
        probe("key", "type 12a after 5000", "100");
        later(name, " typed", 6500);
        probe("pen", "tap 140 150 after 7000", "200");
        later(name, " right", 8500);
        probe("pen", "tap 14 175 after 9000", "200");
        probe("pen", "tap 14 175 after 10000", "200");
    }
    err = SysAppLaunch(card, id, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    picture(name);
    number("launched", name, err);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static LocalID found[12];
    DmSearchStateType search;
    UInt16 card, own, count = 0, i, attributes;
    LocalID id, self;
    DateTimeType date;
    Char name[32];
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    SysCurAppDatabase(&own, &self);
    for (err = DmGetNextDatabaseByTypeCreator(true, &search, 'appl', 0, false, &card, &id);
         !err && count < 12;
         err = DmGetNextDatabaseByTypeCreator(false, &search, 'appl', 0, false, &card, &id)) {
        DmDatabaseInfo(card, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        if (id != self && !(attributes & dmHdrAttrReadOnly))
            found[count++] = id;
    }
    PrefSetPreference(prefDateFormat, dfDMYWithDots);
    PrefSetPreference(prefLongDateFormat, dfDMYLongWithDot);
    PrefSetPreference(prefTimeFormat, tfColon24h);
    PrefSetPreference(prefNumberFormat, nfPeriodComma);
    PrefSetPreference(prefWeekStartDay, 1);
    date.second = 45;
    date.minute = 59;
    date.hour = 23;
    date.day = 28;
    date.month = 2;
    date.year = 2004;
    TimSetSeconds(TimDateTimeToSeconds(&date));
    for (i = 0; i < count; i++) {
        DmDatabaseInfo(0, found[i], name, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        run(0, found[i], name, 1);
        run(0, found[i], name, 2);
    }
    probeEnd();
    return 0;
}
