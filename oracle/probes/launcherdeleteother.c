/*
 * The Launcher, the ROM's, run as a program, as `launcher` runs it, the
 * clock set and the battery read before, and a program's database made
 * first: "Victim", of resources, type 'appl', none in it. The host taps
 * the silkscreen's Menu and the App menu's Delete, pictured: Victim
 * listed by its database's name; Victim's row, pictured; Delete...,
 * pictured: the alert asking; Yes, pictured: Victim gone, the free
 * memory a K more; Done, pictured; the Calculator's button, which stops
 * it. Then whether Victim is found. Taps 400 ticks apart, as in
 * `launcherprefs`. Screens by hash only.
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
    number("made", "", DmCreateDatabase(0, "Victim", 'PLvc', 'appl', true));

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
    ask(14, 206, 2400);
    ask(30, 20, 2800);
    pictureLater("delete", 4000);
    ask(40, 71, 4400);
    pictureLater("selected", 5200);
    ask(70, 146, 5600);
    pictureLater("confirm", 6400);
    ask(20, 146, 6800);
    pictureLater("deleted", 7600);
    ask(25, 146, 8000);
    pictureLater("launcher", 8800);
    ask(146, 175, 9200);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    number("found after", "", DmFindDatabase(0, "Victim") != 0);
    probeEnd();
    return 0;
}
