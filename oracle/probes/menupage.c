/*
 * The scroll buttons with a menu open: Memo Pad launched, the host taps
 * Menu and presses the up button, pictured; Menu and the down button,
 * pictured; taps Find, writes an i, and over its dialog does the same, both
 * pictured; then Menu and the silkscreen's Find, pictured; and
 * Applications, which stops Memo Pad. Screens by hash only.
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
    probe("button", "press up after 3000", "200");
    pictureLater("list, up", 4050);
    ask(14, 206, 4700);
    probe("button", "press down after 5700", "200");
    pictureLater("list, down", 6750);
    ask(146, 206, 7400);
    probe("pen", "stroke 50,172 50,208 after 8700", "1000");
    ask(14, 206, 10400);
    probe("button", "press up after 11400", "200");
    pictureLater("find, up", 12450);
    ask(14, 206, 13100);
    probe("button", "press down after 14100", "200");
    pictureLater("find, down", 15150);
    ask(14, 206, 15800);
    ask(146, 206, 16700);
    pictureLater("find, find", 17850);
    ask(14, 175, 18500);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    database("MemoDB");

    probeEnd();
    return 0;
}
