/*
 * The Launcher, the ROM's, run as a program, as `launcher` runs it, the
 * clock set to 1998-01-01 at 10:00 and the battery read before. The host
 * taps the silkscreen's Applications, which the Launcher takes itself:
 * its next category, pictured; its category trigger, pictured; All. Then
 * Menu, Options, pictured; Preferences, pictured; View By, pictured;
 * List and OK, its programs listed, pictured; the Calculator's button,
 * which stops it. The taps are 400 ticks apart, the emulator's battery
 * reading otherwise before long what PalmLoom does not model, and the
 * Launcher drawing its gauge again with it. Screens by hash only.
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

/* Twenty items, "Task 01" to "Task 20", priority 5, no due date, no
 * note, after the ROM's, Unfiled. */
UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID memo;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    memo = DmFindDatabase(0, "Launcher");
    if (!memo) {
        probeEnd();
        return 0;
    }
    {
        UInt8 percent = 0xEE;

        number("volts", "before", SysBatteryInfo(false, 0, 0, 0, 0, 0, &percent));
        number("percent", "before", percent);
    }
    /* 1998-01-01 at 10:00, that both references' clocks agree. */
    TimSetSeconds(0xB0D08D00UL + 36000UL);
    probeNote("launch");
    pictureLater("launch", 2000);
    ask(14, 175, 2400);
    pictureLater("next", 2800);
    ask(140, 6, 3200);
    pictureLater("categories", 3600);
    ask(100, 6, 4000);
    pictureLater("all", 4400);
    ask(14, 206, 4800);
    ask(50, 6, 5200);
    pictureLater("options", 5600);
    ask(60, 20, 6000);
    pictureLater("prefs", 6400);
    ask(65, 120, 6800);
    pictureLater("viewby", 7200);
    ask(65, 119, 7600);
    ask(25, 147, 8000);
    pictureLater("list", 8800);
    ask(146, 175, 9200);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    probeEnd();
    return 0;
}
