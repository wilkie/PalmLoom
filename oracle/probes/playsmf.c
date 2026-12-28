/*
 * SndPlaySmf of each record of "System MIDI Sounds": the milliseconds
 * sndSmfCmdDuration gives; what it returns and the ticks it takes to
 * play it whole; the first again with options: all of it at the greatest
 * amplitude, not to be interrupted and to be, at 1 and at nought; to its
 * 400th millisecond, from its 100th to its 400th, and from its 1,000th.
 */

#include "probe.h"

static void number(const Char *function, UInt16 at, Int32 value)
{
    Char args[12];
    StrIToA(args, at);
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void played(const Char *what, UInt16 at, UInt8 *smf, SndSmfOptionsType *options)
{
    Char name[32];
    UInt32 start, ticks;
    Err error;

    /* From a tick's edge. */
    start = TimGetTicks();
    while (TimGetTicks() == start)
        ;
    start = TimGetTicks();
    error = SndPlaySmf(NULL, sndSmfCmdPlay, smf, options, NULL, NULL, false);
    ticks = TimGetTicks() - start;
    StrCopy(name, what);
    StrCat(name, " returns");
    number(name, at, error);
    StrCopy(name, what);
    StrCat(name, " ticks");
    number(name, at, ticks);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef db;
    UInt16 index, count;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    db = DmOpenDatabaseByTypeCreator('smfr', 'psys', dmModeReadOnly);
    count = DmNumRecords(db);
    number("records", 0, count);
    for (index = 0; index < count; index++) {
        SndSmfOptionsType options;
        MemHandle record = DmQueryRecord(db, index);
        UInt8 *head = MemHandleLock(record);
        UInt8 *smf = head + head[4];

        MemSet(&options, sizeof options, 0);
        number("duration returns", index,
            SndPlaySmf(NULL, sndSmfCmdDuration, smf, &options, NULL, NULL, false));
        number("duration ms", index, options.dwEndMilliSec);
        played("whole", index, smf, NULL);
        if (index == 0) {
            MemSet(&options, sizeof options, 0);
            options.dwEndMilliSec = sndSmfPlayAllMilliSec;
            options.amplitude = sndMaxAmp;
            played("all", index, smf, &options);
            options.interruptible = true;
            played("all, interruptible", index, smf, &options);
            options.amplitude = 1;
            played("quiet", index, smf, &options);
            options.amplitude = 0;
            played("silent", index, smf, &options);
            options.amplitude = sndMaxAmp;
            options.dwEndMilliSec = 400;
            played("to 400", index, smf, &options);
            options.dwStartMilliSec = 100;
            played("100 to 400", index, smf, &options);
            options.dwStartMilliSec = 1000;
            options.dwEndMilliSec = sndSmfPlayAllMilliSec;
            played("from 1000", index, smf, &options);
        }
        MemHandleUnlock(record);
    }
    DmCloseDatabase(db);
    probeEnd();
    return 0;
}
