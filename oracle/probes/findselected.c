/*
 * Find over a field with the focus: Memo Pad launched; Find, "Memo"
 * typed, OK, the results cancelled, so that the word is kept. The first
 * memo opened, its field with the focus and nothing chosen; Find, the
 * dialog given the word kept, pictured; Cancel. Menu, the Record menu
 * pictured; Edit, pictured; Select All, the memo all chosen, pictured;
 * Find, the dialog given as much of the memo as Find keeps, pictured;
 * OK, the results pictured, the word cut with an ellipsis to fit; Cancel,
 * the memo pictured; and Applications, which stops Memo Pad. The word
 * kept after, to its end, from Saved Preferences. MemoDB after. Screens
 * by hash only.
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
    probe("key", "type Memo after 3000", "0");
    ask(20, 146, 4500);
    ask(25, 147, 8000);
    ask(40, 23, 9500);
    ask(146, 206, 11000);
    pictureLater("find1", 12000);
    ask(68, 146, 12500);
    ask(14, 206, 13500);
    pictureLater("menu", 14500);
    ask(58, 5, 15000);
    pictureLater("edit menu", 16000);
    ask(70, 64, 16500);
    pictureLater("all", 17500);
    ask(146, 206, 18000);
    pictureLater("find2", 19000);
    ask(20, 146, 19500);
    pictureLater("results2", 22500);
    ask(25, 147, 23000);
    pictureLater("back2", 24000);
    ask(14, 175, 25000);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    {
        DmOpenRef db = PrefOpenPreferenceDB(true);
        MemHandle h = db ? DmGet1Resource('psys', 2) : 0;

        if (h) {
            Char *word = (Char *)MemHandleLock(h);

            probeHex(probeResult, (const UInt8 *)word, StrLen(word) + 1);
            probe("kept", "psys 2", probeResult);
            MemHandleUnlock(h);
            DmReleaseResource(h);
        }
        if (db)
            DmCloseDatabase(db);
    }
    database("MemoDB");

    probeEnd();
    return 0;
}
