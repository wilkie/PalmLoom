/*
 * The device turning itself off in the built-in applications, the Address Book and Calculator:
 * in the view each opens with, then with its menu open; turned on by the
 * first hard button, given that application for its own, and the Memo Pad, the button left the Date Book's.
 * Each is pictured off and on, by hash only, and left by Applications.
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

static void left(const Char *name, UInt32 creator)
{
    LocalID id = DmFindDatabase(0, name);
    UInt32 result = 0, was = PrefGetPreference(prefHard1CharAppCreator), seconds, ticks;
    Err err;

    probeNote(name);
    if (!id)
        return;
    if (creator)
        PrefSetPreference(prefHard1CharAppCreator, creator);
    later(name, " off", 9000);
    probe("button", "press 1 after 9500", "300");
    later(name, " on", 11000);
    probe("pen", "tap 14 206 after 11500", "200");
    later(name, " menu", 12500);
    later(name, " menu off", 21000);
    probe("button", "press 1 after 21500", "300");
    later(name, " menu on", 23000);
    probe("pen", "tap 14 175 after 23500", "200");
    EvtResetAutoOffTimer();
    ticks = TimGetTicks();
    seconds = TimGetSeconds();
    err = SysAppLaunch(0, id, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    ticks = TimGetTicks() - ticks;
    seconds = TimGetSeconds() - seconds;
    number("launched", name, err);
    number("off two seconds or more", name, seconds * 100 > ticks + 200);
    picture(name);
    PrefSetPreference(prefHard1CharAppCreator, was);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    SysSetAutoOffTime(3);
    left("Address Book", 'addr');
    left("Calculator", 'calc');
    left("Memo Pad", 0);
    probeEnd();
    return 0;
}
