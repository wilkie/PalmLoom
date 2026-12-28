/*
 * The menu over Find's dialog: Memo Pad launched, the host taps the
 * silkscreen's Find, writes an i, taps Menu at its edge, pictured; a place
 * outside the menu, pictured; then through the menu Select All, Cut and
 * Paste, each pictured; an i written with the menu open, pictured; Keyboard,
 * pictured; and Applications, which stops Memo Pad.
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
    probe("pen", "stroke 50,172 50,208 after 3000", "1000");
    ask(3, 211, 5000);
    pictureLater("menu", 6000);
    ask(150, 60, 6500);
    pictureLater("away", 7500);
    ask(14, 206, 8000);
    ask(60, 62, 9000);
    pictureLater("select all", 10000);
    ask(14, 206, 10500);
    ask(60, 30, 11500);
    pictureLater("cut", 12500);
    ask(14, 206, 13000);
    ask(60, 52, 14000);
    pictureLater("paste", 15000);
    ask(14, 206, 15500);
    probe("pen", "stroke 50,172 50,208 after 16500", "1000");
    pictureLater("typed", 18500);
    ask(14, 206, 19000);
    ask(60, 78, 20000);
    pictureLater("keyboard", 21500);
    ask(14, 175, 22000);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    database("MemoDB");

    probeEnd();
    return 0;
}
