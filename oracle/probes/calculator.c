/*
 * The Calculator, the ROM's own: found, and launched as a program launches
 * another, to its first screen; the host taps 4, 5, times, 6 and equals,
 * picturing the display as it goes, then Applications, which stops it
 * (oracle/host/record.lua). What it looks like is the ROM's, and is
 * recorded by hash only.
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

static void database(const Char *name)
{
    LocalID id = DmFindDatabase(0, name);
    UInt32 type = 0, creator = 0;
    UInt16 attributes = 0;

    number("found", name, id != 0);
    if (!id)
        return;
    DmDatabaseInfo(0, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, &type, &creator);
    number("type", name, (Int32)type);
    number("creator", name, (Int32)creator);
    number("attributes", name, attributes);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID calculator;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("find");
    database("Calculator");
    calculator = DmFindDatabase(0, "Calculator");
    if (!calculator) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    pictureLater("first", 1500);
    ask(48, 82, 2000);
    ask(81, 82, 3000);
    pictureLater("typed", 3700);
    ask(146, 82, 4000);
    ask(114, 82, 5000);
    pictureLater("second", 5700);
    ask(146, 150, 6000);
    pictureLater("result", 6700);
    ask(14, 175, 7000);
    err = SysAppLaunch(0, calculator, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");

    probeEnd();
    return 0;
}
