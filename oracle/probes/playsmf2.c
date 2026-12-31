/*
 * What stops SndPlaySmf, and what else it takes, of the longest of the
 * System's MIDI sounds.
 *
 * * `key`: a key waiting already: with no options, to be interrupted and
 *   not; whether the key is still there after.
 * * `tap`: a tap the host makes three tenths of a second after it begins.
 * * `record`: given the record itself, its header before the tune.
 * * `channels`: a range that no note is in, one backwards, one past 15.
 * * `blocking`: a callback asked how it is while it waits: how often, the
 *   greatest of the ticks it is told, its data; answering no at the
 *   fourth. `completion`: how often called, and its data.
 */

#include "probe.h"

static UInt16 asked, stop, completed;
static Int32 most;
static UInt32 data, chanGiven;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Boolean blocking(void *chan, UInt32 user, Int32 ticks)
{
    asked++;
    data = user;
    chanGiven = (UInt32) chan;
    if (ticks > most)
        most = ticks;
    return asked != stop;
}

static void completion(void *chan, UInt32 user)
{
    completed++;
    data = user;
    chanGiven = (UInt32) chan;
}

static void drain(const Char *what)
{
    EventType e;
    UInt16 keys = 0, pens = 0;

    do {
        EvtGetEvent(&e, 5);
        keys += e.eType == keyDownEvent;
        pens += e.eType == penDownEvent;
    } while (e.eType != nilEvent);
    number("keys after", what, keys);
    number("pens after", what, pens);
}

static void play(const Char *what, UInt8 *smf, SndSmfOptionsType *options,
    SndSmfChanRangeType *range, SndSmfCallbacksType *callbacks)
{
    UInt32 start = TimGetTicks(), ticks;
    Err error;

    while (TimGetTicks() == start)
        ;
    start = TimGetTicks();
    error = SndPlaySmf(NULL, sndSmfCmdPlay, smf, options, range, callbacks, false);
    ticks = TimGetTicks() - start;
    number("returns", what, error);
    number("ticks", what, ticks);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef db;
    UInt16 index, count, longest = 0;
    UInt32 most_ms = 0;
    SndSmfOptionsType options;
    SndSmfChanRangeType range;
    SndSmfCallbacksType callbacks;
    UInt8 *head, *smf;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    db = DmOpenDatabaseByTypeCreator('smfr', 'psys', dmModeReadOnly);
    count = DmNumRecords(db);
    for (index = 0; index < count; index++) {
        MemHandle record = DmQueryRecord(db, index);

        head = MemHandleLock(record);
        MemSet(&options, sizeof options, 0);
        SndPlaySmf(NULL, sndSmfCmdDuration, head + head[4], &options, NULL, NULL, false);
        if (options.dwEndMilliSec > most_ms) {
            most_ms = options.dwEndMilliSec;
            longest = index;
        }
        MemHandleUnlock(record);
    }
    head = MemHandleLock(DmQueryRecord(db, longest));
    smf = head + head[4];
    number("longest", "", longest);
    drain("launch");

    play("whole", smf, NULL, NULL, NULL);
    EvtEnqueueKey('a', 0, 0);
    play("key, no options", smf, NULL, NULL, NULL);
    drain("key, no options");
    MemSet(&options, sizeof options, 0);
    options.dwEndMilliSec = sndSmfPlayAllMilliSec;
    options.amplitude = 64;
    options.interruptible = true;
    EvtEnqueueKey('a', 0, 0);
    play("key, interruptible", smf, &options, NULL, NULL);
    drain("key, interruptible");
    options.interruptible = false;
    EvtEnqueueKey('a', 0, 0);
    play("key, not interruptible", smf, &options, NULL, NULL);
    drain("key, not interruptible");

    probe("pen", "tap 80 80 after 300", "100");
    play("tap, no options", smf, NULL, NULL, NULL);
    drain("tap, no options");

    play("record", head, NULL, NULL, NULL);
    range.bFirstChan = 14;
    range.bLastChan = 15;
    play("channels 14 to 15", smf, NULL, &range, NULL);
    range.bFirstChan = 5;
    range.bLastChan = 3;
    play("channels 5 to 3", smf, NULL, &range, NULL);
    range.bFirstChan = 0;
    range.bLastChan = 16;
    play("channels 0 to 16", smf, NULL, &range, NULL);

    MemSet(&callbacks, sizeof callbacks, 0);
    callbacks.blocking.funcP = (MemPtr) blocking;
    callbacks.blocking.dwUserData = 1234567;
    callbacks.completion.funcP = (MemPtr) completion;
    callbacks.completion.dwUserData = 7654321;
    play("callbacks", smf, NULL, NULL, &callbacks);
    number("asked", "callbacks", asked);
    number("most ticks", "callbacks", most);
    number("completed", "callbacks", completed);
    number("data", "callbacks", data);
    number("channel", "callbacks", chanGiven);
    asked = completed = 0;
    stop = 4;
    callbacks.completion.funcP = 0;
    play("stopped at the fourth", smf, NULL, NULL, &callbacks);
    number("asked", "stopped at the fourth", asked);
    number("data", "stopped at the fourth", data);
    probeEnd();
    return 0;
}
