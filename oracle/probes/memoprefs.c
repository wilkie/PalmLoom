/*
 * Memo Pad's Preferences and About, the ROM's: launched on its list, the
 * host taps Menu, Options and Preferences, opens its Sort by popup over
 * the dialog and pictures it, chooses Alphabetic and pictures it, taps
 * OK and pictures the list; then Menu, Options and About Memo Pad,
 * pictured, its OK tapped and pictured; and taps Applications, which
 * stops it (oracle/host/record.lua). MemoDB after.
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
    LocalID memo;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("find");
    database("Memo Pad");
    database("MemoDB");
    memo = DmFindDatabase(0, "Memo Pad");
    if (!memo) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    ask(14, 206, 2000);
    ask(70, 7, 3500);
    ask(60, 32, 5000);
    ask(80, 125, 6500);
    pictureLater("popup", 8000);
    ask(80, 136, 8500);
    pictureLater("alpha", 10000);
    ask(22, 147, 10500);
    pictureLater("ok", 12000);
    ask(14, 206, 12500);
    ask(70, 7, 14000);
    ask(60, 43, 15500);
    pictureLater("about", 17000);
    ask(80, 147, 17500);
    pictureLater("aboutok", 19000);
    ask(14, 175, 19500);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    database("MemoDB");

    probeEnd();
    return 0;
}
