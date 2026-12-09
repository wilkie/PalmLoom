/*
 * The General panel of Preferences changing the sounds: the clock set to
 * midnight first, as for the other panels; launched; the host chooses Low
 * for System Sound, pictured; Medium for Alarm Sound, pictured; Off for
 * Game Sound, pictured; then Applications, which stops it
 * (oracle/host/record.lua). The system's choices 8 to 36 read after, and
 * the volumes set back. Screens by hash only.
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

    app = DmFindDatabase(0, "General");
    if (!app) {
        probeEnd();
        return 0;
    }

    TimSetSeconds(0xB0D08D00);
    probeNote("launch");
    pictureLater("launch", 2000);
    ask(105, 89, 2500);
    ask(105, 100, 3500);
    pictureLater("system", 4500);
    ask(105, 107, 5000);
    ask(105, 129, 6000);
    pictureLater("alarm", 7000);
    ask(105, 125, 7500);
    ask(105, 119, 8500);
    pictureLater("game", 9500);
    ask(14, 175, 10000);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    {
        UInt16 c;
        Char which[4];
        for (c = 8; c <= 36; c++) {
            probeNumber(which, c);
            number("choice", which, (Int32)PrefGetPreference((SystemPreferencesChoice)c));
        }
    }
    {
        UInt16 loud = 64;

        PrefSetPreference(prefSysSoundVolume, 64);
        PrefSetPreference(prefGameSoundVolume, 64);
        PrefSetPreference(prefAlarmSoundVolume, 64);
        SndSetDefaultVolume(&loud, &loud, 0);
    }
    picture("after");


    probeEnd();
    return 0;
}
