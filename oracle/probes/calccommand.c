/*
 * The command stroke in the Calculator, over its keys, and the backspace
 * stroke, to its display: the host taps 7, writes the command stroke,
 * pictured; taps 5, writes a backspace, pictured; taps 5, pictured; and
 * Applications, which stops it. Screens by hash only.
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
    ask(40, 40, 2000);
    probe("pen", "stroke 40,205 70,175 after 3000", "1000");
    pictureLater("command", 4900);
    ask(80, 100, 7000);
    probe("pen", "stroke 65,190 35,190 after 8000", "1000");
    pictureLater("backspace", 9900);
    ask(80, 100, 10500);
    pictureLater("five", 11500);
    ask(14, 175, 12000);
    err = SysAppLaunch(0, calculator, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");

    probeEnd();
    return 0;
}
