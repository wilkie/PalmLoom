/*
 * The Formats panel of Preferences changing the formats: the clock set to
 * midnight first, as for the other panels; launched, pictured; the host
 * chooses HH:MM for the time, pictured; D/M/Y for the date, pictured;
 * 1.000,00 for numbers, pictured; Monday for the week's first day,
 * pictured; then Applications, which stops it (oracle/host/record.lua).
 * The system's choices 1 to 7 read after, and the formats set back.
 * Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void ask(Int16 x, Int16 y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    if (after) {
        StrCopy(p, " after ");
        probeNumber(p + 7, after);
    }
    probeNumber(probeResult, 200);
    probe("pen", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID app;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    app = DmFindDatabase(0, "Formats");
    if (!app) {
        probeEnd();
        return 0;
    }

    TimSetSeconds(0xB0D08D00);
    probeNote("launch");
    pictureLater("launch", 2000);
    ask(115, 45, 2500);
    ask(115, 56, 3500);
    pictureLater("time", 4500);
    ask(115, 69, 5000);
    ask(115, 80, 6000);
    pictureLater("date", 7000);
    ask(115, 123, 7500);
    ask(115, 119, 8500);
    pictureLater("numbers", 9500);
    ask(100, 106, 10000);
    ask(100, 116, 11000);
    pictureLater("monday", 12000);
    ask(14, 175, 12500);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    {
        UInt16 c;
        Char which[4];
        for (c = 1; c <= 7; c++) {
            probeNumber(which, c);
            number("choice", which, (Int32)PrefGetPreference((SystemPreferencesChoice)c));
        }
    }
    PrefSetPreference(prefDateFormat, 0);
    PrefSetPreference(prefLongDateFormat, 7);
    PrefSetPreference(prefWeekStartDay, 0);
    PrefSetPreference(prefTimeFormat, 1);
    PrefSetPreference(prefNumberFormat, 0);
    picture("after");


    probeEnd();
    return 0;
}
