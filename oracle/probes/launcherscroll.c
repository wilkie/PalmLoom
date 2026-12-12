/*
 * The Launcher, the ROM's, run as a program, as `launcher` runs it, the
 * clock set and the battery read before. The host taps the silkscreen's
 * Menu and the App menu's Info, pictured: the free memory and each
 * program's size; Version, pictured; the scroll button's lower half,
 * pictured: the list a page on, to the probe's own row, its version read
 * from its database's header; again, pictured: the list's end; Records,
 * pictured; Done, pictured; the Calculator's button, which stops it.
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
    ask(14, 206, 2400);
    ask(30, 53, 2800);
    pictureLater("info", 4000);
    ask(80, 146, 4400);
    pictureLater("version", 5200);
    probe("button", "press down after 5400", "200");
    pictureLater("down", 6000);
    probe("button", "press down after 6200", "200");
    pictureLater("down again", 6800);
    ask(115, 146, 7000);
    pictureLater("records", 7800);
    ask(25, 146, 8200);
    pictureLater("closed", 9000);
    ask(146, 175, 9400);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    probeEnd();
    return 0;
}
