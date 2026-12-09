/*
 * The Buttons panel of Preferences changing a button: the clock set to
 * midnight first, as for the other panels; launched, pictured; the host
 * taps the Date Book button's popup, pictured; HotSync, pictured; then
 * Applications, which stops it (oracle/host/record.lua). Launched again,
 * pictured, and stopped. The system's choices 20 to 28 read after, and
 * the first button set back to the Date Book. Screens by hash only.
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

    app = DmFindDatabase(0, "Buttons");
    if (!app) {
        probeEnd();
        return 0;
    }

    TimSetSeconds(0xB0D08D00);
    probeNote("launch");
    pictureLater("launch", 2000);
    ask(60, 62, 2500);
    pictureLater("popup", 3500);
    ask(60, 85, 4000);
    pictureLater("chosen", 5000);
    ask(14, 175, 5500);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    probeNote("again");
    pictureLater("again", 2000);
    ask(14, 175, 2500);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched again", "", err);
    {
        UInt16 c;
        Char which[4];
        for (c = 20; c <= 28; c++) {
            probeNumber(which, c);
            number("choice", which, (Int32)PrefGetPreference((SystemPreferencesChoice)c));
        }
    }
    PrefSetPreference(prefHard1CharAppCreator, 'date');


    probeEnd();
    return 0;
}
