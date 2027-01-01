/*
 * As trapcost, of events taken: a key queued by EvtEnqueueKey and taken by
 * EvtGetEvent, and then given to SysHandleEvent, a letter and a next
 * field's; and the queueing by itself, the queue flushed after.
 */

#include "probe.h"

static UInt32 before;

static void start(void)
{
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
}

static void report(const Char *name)
{
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType e;
    UInt16 i, j;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    while (EvtGetEvent(&e, 0), e.eType != nilEvent)
        ;
    start();
    for (i = 0; i < 400; i++) {
        EvtEnqueueKey('x', 0, 0);
        EvtGetEvent(&e, evtWaitForever);
    }
    report("a key queued and taken, 400");
    start();
    for (j = 0; j < 100; j++) {
        for (i = 0; i < 4; i++)
            EvtEnqueueKey('x', 0, 0);
        EvtFlushKeyQueue();
    }
    report("four keys queued and flushed, 100");
    start();
    for (i = 0; i < 400; i++) {
        EvtEnqueueKey(nextFieldChr, 0, 0);
        EvtGetEvent(&e, evtWaitForever);
        SysHandleEvent(&e);
    }
    report("a key queued, taken and handled, 400");
    start();
    for (i = 0; i < 400; i++) {
        EvtEnqueueKey(nextFieldChr, 0, 0);
        EvtGetEvent(&e, evtWaitForever);
    }
    report("a next field's key queued and taken, 400");
    start();
    for (i = 0; i < 400; i++) {
        EvtEnqueueKey('x', 0, 0);
        EvtGetEvent(&e, evtWaitForever);
        SysHandleEvent(&e);
    }
    report("a letter queued, taken and handled, 400");
    probeEnd();
    return 0;
}
