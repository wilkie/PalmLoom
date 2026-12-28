/*
 * Find's results dragged over: Memo Pad launched, the host taps the
 * silkscreen's Find, types "Memo" and taps OK; the results pictured; the
 * first match dragged off to below the lines, pictured, and off to the
 * line over it, pictured; from an empty line onto it, pictured; then
 * Cancel, Memo Pad's list pictured, and Applications, which stops Memo Pad. MemoDB after. Screens by hash only.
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

static void stroke(const Char *points, Int32 after)
{
    Char args[60];
    Char *p;

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    p = args + StrLen(args);
    probeNumber(p, after);
    probeNumber(probeResult, 1000);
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
    ask(146, 206, 2000);
    probe("key", "type Memo after 3000", "0");
    ask(20, 146, 4500);
    pictureLater("results", 7500);
    stroke("60,50 60,110", 8000);
    pictureLater("off", 10000);
    stroke("60,50 60,37", 10500);
    pictureLater("over", 12500);
    stroke("60,110 60,50", 13000);
    pictureLater("onto", 15000);
    ask(25, 147, 15500);
    pictureLater("cancelled", 16500);
    ask(14, 175, 17500);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    database("MemoDB");

    probeEnd();
    return 0;
}
