/*
 * An alarm set for another program installed, one that does not run: it
 * goes off while the probe waits for events, and that program is launched
 * for it, twice, as another waits. What it shows, before and after a tap
 * where its dialog may have a button, the events that come, whether an
 * alarm of its own is left. The program's own features are set first as it
 * sets them when run, where it is one that keeps in them when its alarm is
 * (1) and its database's ID (2): told of the first alarm it sets another,
 * and told of that it shows its alert.
 */

#define PICTURE_LATER
#define TIMER 1414082869UL
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void gone(UInt16 card, LocalID id, const Char *name, UInt32 reference)
{
    EventType e;
    UInt32 until, left = 0, since = TimGetTicks();
    Char args[48];

    FtrSet(TIMER, 1, TimGetSeconds() + 3);
    FtrSet(TIMER, 2, id);
    number("AlmSetAlarm", name, AlmSetAlarm(card, id, reference, TimGetSeconds() + 2, false));
    StrCopy(args, name);
    StrCat(args, reference ? " gone off, 1" : " gone off, 0");
    pictureLater(args, 3500);
    probe("pen", "tap 25 148 after 5500", "200");
    StrCat(args, " tapped");
    pictureLater(args, 7500);
    until = TimGetTicks() + 850;
    while (TimGetTicks() < until) {
        EvtGetEvent(&e, 50);
        if (e.eType != nilEvent && e.eType != penMoveEvent)
            number("event", name, e.eType);
        SysHandleEvent(&e);
    }
    number("tenths of a second", name, (TimGetTicks() - since) / 10);
    number("reference left", name, AlmGetAlarm(card, id, &left));
    number("an alarm left", name, left != 0);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmSearchStateType search;
    UInt16 card, own, attributes;
    LocalID id, self;
    Char name[32];
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    SysCurAppDatabase(&own, &self);
    for (err = DmGetNextDatabaseByTypeCreator(true, &search, 'appl', 0, false, &card, &id); !err;
         err = DmGetNextDatabaseByTypeCreator(false, &search, 'appl', 0, false, &card, &id)) {
        StrCopy(name, "the other");
        DmDatabaseInfo(card, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        if (id == self || (attributes & dmHdrAttrReadOnly))
            continue;
        gone(card, id, name, 0);
        gone(card, id, name, 1);
        picture(name);
    }
    probeEnd();
    return 0;
}
