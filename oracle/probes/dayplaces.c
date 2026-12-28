/*
 * Days chosen in a month not the chosen date's, in SelectDay: the Date
 * Book's Go to from its day view, March tapped and the place of its 11th;
 * Go to again, April, and the place after its 30th; Go to again, May, and
 * the place before its 1st; Go to again and August, whose 31st begins a
 * week, and the place after it, pictured with the day view after each;
 * then Applications. Screens by hash only.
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
    database("Date Book");
    datebook = DmFindDatabase(0, "Date Book");
    if (!datebook) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    ask(118, 152, 2000);
    ask(67, 39, 3000);
    pictureLater("march", 3900);
    ask(78, 90, 4300);
    pictureLater("11th", 5500);
    ask(118, 152, 6000);
    ask(92, 39, 7000);
    ask(120, 120, 8000);
    pictureLater("after", 9200);
    ask(118, 152, 9700);
    ask(116, 39, 10700);
    ask(78, 80, 11700);
    pictureLater("before", 12900);
    ask(118, 152, 13400);
    ask(44, 53, 14400);
    pictureLater("august", 15300);
    ask(58, 130, 15700);
    pictureLater("sixth", 16900);
    ask(14, 175, 17500);
    err = SysAppLaunch(0, datebook, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");

    probeEnd();
    return 0;
}
