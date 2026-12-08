/*
 * The General panel of Preferences: the clock set to midnight, the first
 * of 1998, so both references show the same time; launched, pictured; the
 * host taps the list of panels, pictured; taps off the list, pictured;
 * taps Auto-off after, pictured; taps off its list, pictured; then
 * Applications, which stops it (oracle/host/record.lua). The panel
 * launches Preferences itself, finds the IrDA Library, lists the panels.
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

    app = DmFindDatabase(0, "General");
    if (!app) {
        probeEnd();
        return 0;
    }

    TimSetSeconds(0xB0D08D00);
    probeNote("launch");
    pictureLater("launch", 2000);
    ask(140, 5, 2500);
    pictureLater("panels", 3500);
    ask(40, 100, 4000);
    pictureLater("closed", 5000);
    ask(110, 72, 5500);
    pictureLater("autooff", 6500);
    ask(10, 150, 7000);
    pictureLater("chosen", 8000);
    ask(14, 175, 8500);
    err = SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");


    probeEnd();
    return 0;
}
