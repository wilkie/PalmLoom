/*
 * The insertion point while the pen is held on a dialog's title: Memo Pad
 * launched, the host taps the silkscreen's Find, whose field blinks; holds
 * the pen on the dialog's title for two seconds, pictured each half second,
 * and after; then a few rows under the title, the same; taps Cancel, and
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
    ask(146, 206, 2000);
    probe("pen", "tap 120 105 after 4000", "2000");
    pictureLater("title 1", 4650);
    pictureLater("title 2", 5150);
    pictureLater("title 3", 5650);
    pictureLater("title 4", 6150);
    pictureLater("title 5", 6650);
    pictureLater("title 6", 7150);
    probe("pen", "tap 120 113 after 9000", "2000");
    pictureLater("under 1", 9650);
    pictureLater("under 2", 10150);
    pictureLater("under 3", 10650);
    pictureLater("under 4", 11150);
    pictureLater("under 5", 11650);
    pictureLater("under 6", 12150);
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
