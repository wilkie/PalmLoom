/*
 * The Calculator's button while the Calculator runs: the host taps 7 and
 * 8, pictured; the button, pictured; 9, pictured; Menu, Options and About
 * Calculator, a dialog, pictured; the button, pictured; its OK, pictured;
 * and Applications, which stops it. Screens by hash only.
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
    ask(48, 82, 2000);
    ask(81, 82, 3000);
    pictureLater("typed", 3700);
    ask(146, 178, 4000);
    pictureLater("button", 5000);
    ask(48, 82, 5500);
    pictureLater("typed on", 6200);
    ask(14, 206, 7000);
    ask(45, 5, 8000);
    ask(60, 30, 9000);
    pictureLater("about", 10000);
    ask(146, 178, 10500);
    pictureLater("button over about", 11500);
    ask(80, 148, 12000);
    pictureLater("back", 13000);
    ask(14, 175, 13500);
    err = SysAppLaunch(0, calculator, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");

    probeEnd();
    return 0;
}
