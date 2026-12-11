/*
 * The Security program: launched, pictured; the host taps Hide, pictured,
 * and the alert's Hide, pictured; the Password trigger, pictured, types
 * abc, pictured; OK, pictured, types abc again, pictured; OK, pictured;
 * Show, pictured, types abc, pictured; Show, pictured; Forgotten
 * Password, pictured; No, pictured; the Password trigger again, which
 * asks for the current password, pictured; types abc and OK, which offers
 * a new one or Delete, pictured; Delete, pictured; then Applications,
 * which stops it
 * (oracle/host/record.lua). After: the system's preferences' bytes from
 * the twelfth, and whether a password is set. Screens by hash only.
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

/* The system's preferences after: its bytes from the twelfth, where
 * private records are hidden and the device locked. */
static void preferences(void)
{
    SystemPreferencesType prefs;
    Char args[8];
    UInt16 i;

    PrefGetPreferences(&prefs);
    for (i = 12; i < 18; i++) {
        probeNumber(args, i);
        number("preference", args, ((UInt8 *)&prefs)[i]);
    }
    number("password", "", PwdExists());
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

    app = DmFindDatabase(0, "Security");
    if (!app) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    pictureLater("launch", 2000);
    ask(140, 37, 2500);
    pictureLater("hide", 3500);
    ask(25, 146, 4000);
    pictureLater("hidden", 5000);
    ask(120, 58, 5500);
    pictureLater("password", 6500);
    probe("key", "type abc after 7000", "0");
    pictureLater("typed", 8000);
    ask(25, 146, 8500);
    pictureLater("verify", 9500);
    probe("key", "type abc after 10000", "0");
    pictureLater("again", 11000);
    ask(25, 146, 11500);
    pictureLater("assigned", 12500);
    ask(110, 37, 13000);
    pictureLater("show", 14000);
    probe("key", "type abc after 14500", "0");
    pictureLater("entered", 15500);
    ask(25, 146, 16000);
    pictureLater("shown", 17000);
    ask(80, 112, 17500);
    pictureLater("forgotten", 18500);
    ask(65, 146, 19000);
    pictureLater("kept", 20000);
    ask(120, 58, 20500);
    pictureLater("change", 21500);
    probe("key", "type abc after 22000", "0");
    ask(18, 145, 23000);
    pictureLater("current", 24000);
    ask(110, 146, 24500);
    pictureLater("deleted", 25500);
    ask(14, 175, 26000);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    preferences();


    probeEnd();
    return 0;
}
