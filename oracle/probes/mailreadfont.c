/*
 * Mail's message view menus: the host taps the ROM's welcome message,
 * pictured; Menu, its Message menu, pictured; Options, pictured; Font...,
 * pictured; bold and OK, the message laid out again, pictured; Done,
 * pictured; then Applications, which stops it (oracle/host/record.lua).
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

static void button(const Char *which, Int32 after)
{
    Char args[40];

    StrCopy(args, "press ");
    StrCat(args, which);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("button", args, "50");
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

    memo = DmFindDatabase(0, "Mail");
    if (!memo) {
        probeEnd();
        return 0;
    }
    probeNote("launch");
    ask(60, 23, 2000);
    (void)button;
    pictureLater("message", 3000);
    ask(14, 206, 3500);
    pictureLater("menu", 4500);
    ask(107, 5, 5000);
    pictureLater("options", 6000);
    ask(60, 20, 6500);
    pictureLater("fontdialog", 7500);
    ask(79, 123, 8000);
    ask(25, 146, 9000);
    pictureLater("bold", 10000);
    ask(15, 152, 10500);
    pictureLater("list", 11500);
    ask(14, 175, 12000);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    probeEnd();
    return 0;
}
