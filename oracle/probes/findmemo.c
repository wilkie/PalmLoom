/*
 * Find's search from Memo Pad: Memo Pad launched, the host taps the
 * silkscreen's Find, the dialog pictured; types "Memo", pictured; taps OK.
 * Memo Pad is searched first, then the Address Book, the To Do List and
 * Mail; the results pictured: "Matches for", the word in quotes, each
 * program's heading, Memo Pad's "Palm III Basics", and Cancel. Cancel,
 * Memo Pad's list pictured as it was; Find again, the dialog given the
 * word kept, chosen, pictured; Cancel, pictured; and Applications, which
 * stops Memo Pad. The dialog's pictures are taken when its insertion point is off on
 * both ROMs. MemoDB after. Screens by hash only.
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
    pictureLater("find", 3000);
    probe("key", "type Memo after 4000", "0");
    pictureLater("typed", 5100);
    ask(20, 146, 6100);
    pictureLater("results", 9000);
    ask(25, 147, 9500);
    pictureLater("cancelled", 11000);
    ask(146, 206, 11500);
    pictureLater("again", 13000);
    ask(68, 146, 14000);
    pictureLater("closed", 15000);
    ask(14, 175, 16000);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    database("MemoDB");

    probeEnd();
    return 0;
}
