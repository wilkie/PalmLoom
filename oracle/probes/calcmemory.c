/*
 * The Calculator's other keys, the ROM's: the host taps 1, the point and
 * 5, pictured; +/-, pictured; M+ and C, pictured; 9, divide, 0 and
 * equals, pictured; C and MR, pictured; times, 2 and equals, pictured;
 * CE, pictured; MC and MR, pictured; 40, plus, 10 and percent, pictured;
 * equals, pictured; then Applications, which stops it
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
    ask(48, 112, 2000);
    ask(81, 152, 3000);
    ask(81, 82, 4000);
    pictureLater("decimal", 4700);
    ask(146, 40, 5000);
    pictureLater("negated", 5700);
    ask(16, 109, 6000);
    ask(16, 152, 7000);
    pictureLater("cleared", 7700);
    ask(114, 40, 8000);
    ask(146, 62, 9000);
    ask(48, 152, 10000);
    ask(119, 152, 11000);
    pictureLater("byzero", 11700);
    ask(16, 152, 12000);
    ask(16, 86, 13000);
    pictureLater("recalled", 13700);
    ask(146, 82, 14000);
    ask(81, 112, 15000);
    ask(119, 152, 16000);
    pictureLater("times", 16700);
    ask(16, 131, 17000);
    pictureLater("entry", 17700);
    ask(16, 64, 18000);
    ask(16, 86, 19000);
    pictureLater("memclear", 19700);
    ask(48, 82, 20000);
    ask(48, 152, 21000);
    ask(146, 140, 22000);
    ask(48, 112, 23000);
    ask(48, 152, 24000);
    ask(16, 40, 25000);
    pictureLater("percent", 25700);
    ask(119, 152, 26000);
    pictureLater("total", 26700);
    ask(14, 175, 27000);
    err = SysAppLaunch(0, calculator, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");

    probeEnd();
    return 0;
}
