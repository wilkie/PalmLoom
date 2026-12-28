/*
 * The insertion point while the pen is held where nothing follows it:
 * Memo Pad launched, the host taps the silkscreen's Find, whose field
 * blinks; holds the pen above the dialog, outside it, for two seconds,
 * pictured each half second, and after; then on a blank place in it, the
 * same; taps Cancel, and Applications, which stops Memo Pad. Screens by
 * hash only.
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
    ask(146, 206, 2000);
    probe("pen", "tap 120 6 after 4000", "2000");
    pictureLater("outside 1", 4650);
    pictureLater("outside 2", 5150);
    pictureLater("outside 3", 5650);
    pictureLater("outside 4", 6150);
    pictureLater("outside 5", 6650);
    pictureLater("outside 6", 7150);
    probe("pen", "tap 140 146 after 9000", "2000");
    pictureLater("inside 1", 9650);
    pictureLater("inside 2", 10150);
    pictureLater("inside 3", 10650);
    pictureLater("inside 4", 11150);
    pictureLater("inside 5", 11650);
    pictureLater("inside 6", 12150);
    ask(68, 146, 14000);
    ask(14, 175, 15000);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    database("MemoDB");

    probeEnd();
    return 0;
}
