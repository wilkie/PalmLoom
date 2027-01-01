/*
 * Programs of the collection turned off by the auto-off time as they show
 * what they begin with, turned on by the first hard button, tapped, and
 * left by Applications: each installed one in turn, pictured at each.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void later(const Char *name, const Char *state, Int32 after)
{
    Char args[48];

    StrCopy(args, name);
    StrCat(args, state);
    pictureLater(args, after);
}

static void left(UInt16 card, LocalID id, const Char *name)
{
    UInt32 result = 0, seconds, ticks;
    Err err;

    probeNote(name);
    later(name, " first", 2500);
    later(name, " off", 9000);
    probe("button", "press 1 after 9500", "300");
    later(name, " on", 11000);
    probe("pen", "tap 80 90 after 11500", "200");
    later(name, " tapped", 13000);
    probe("pen", "tap 14 175 after 13500", "200");
    EvtResetAutoOffTimer();
    ticks = TimGetTicks();
    seconds = TimGetSeconds();
    err = SysAppLaunch(card, id, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    ticks = TimGetTicks() - ticks;
    seconds = TimGetSeconds() - seconds;
    picture(name);
    number("launched", name, err);
    number("off a second or more", name, seconds * 100 > ticks + 100);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static LocalID found[12];
    DmSearchStateType search;
    UInt16 card, own, count = 0, i, attributes;
    LocalID id, self;
    UInt32 creator;
    Char name[32];
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    SysCurAppDatabase(&own, &self);
    for (err = DmGetNextDatabaseByTypeCreator(true, &search, 'appl', 0, false, &card, &id);
         !err && count < 12;
         err = DmGetNextDatabaseByTypeCreator(false, &search, 'appl', 0, false, &card, &id)) {
        DmDatabaseInfo(card, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        if (id != self && !(attributes & dmHdrAttrReadOnly))
            found[count++] = id;
    }
    SysSetAutoOffTime(3);
    for (i = 0; i < count; i++) {
        DmDatabaseInfo(0, found[i], name, 0, 0, 0, 0, 0, 0, 0, 0, 0, &creator);
        PrefSetPreference(prefHard1CharAppCreator, creator);
        left(0, found[i], name);
    }
    probeEnd();
    return 0;
}
