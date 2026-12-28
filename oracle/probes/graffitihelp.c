/*
 * Graffiti Help, from Find's menu: in Security, the host taps Find, Menu
 * and Graffiti Help, pictured; its down arrow four times, each page
 * pictured; its up arrow, pictured; the scroll button up and down, each
 * pictured; Done, pictured; then Applications. Screens by hash only.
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
    LocalID datebook;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("find");
    database("Security");
    datebook = DmFindDatabase(0, "Security");
    if (!datebook) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    ask(147, 206, 2000);
    ask(14, 206, 3200);
    ask(60, 90, 4400);
    pictureLater("opened", 5600);
    ask(152, 152, 6200);
    pictureLater("down", 7200);
    ask(152, 152, 7800);
    pictureLater("down twice", 8800);
    ask(152, 152, 9400);
    pictureLater("down three times", 10400);
    ask(152, 152, 11000);
    pictureLater("down four times", 12000);
    ask(152, 144, 12600);
    pictureLater("up", 13600);
    probe("button", "press up after 14200", "200");
    pictureLater("page up", 15400);
    probe("button", "press down after 16000", "200");
    pictureLater("page down", 17200);
    ask(25, 150, 17800);
    pictureLater("done", 19000);
    ask(14, 175, 19600);
    err = SysAppLaunch(0, datebook, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");

    probeEnd();
    return 0;
}
