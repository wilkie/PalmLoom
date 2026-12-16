/*
 * As trapcost, of what a program's event loop calls: EvtGetPen with the
 * pen up, EvtAddEventToQueue with EvtGetEvent taking the event back,
 * EvtEventAvail, FrmGetActiveForm, FrmGetObjectIndex and FrmGetObjectPtr
 * of the probe's own form, and KeyCurrentState.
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
    Int32 i;
    Int16 x, y;
    Boolean down;
    EventType e;
    FormType *form;
    volatile UInt32 sink = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);

    start();
    for (i = 0; i < 20000L; i++)
        EvtGetPen(&x, &y, &down);
    report("EvtGetPen, the pen up, 20,000");

    MemSet(&e, sizeof(e), 0);
    e.eType = firstUserEvent;
    start();
    for (i = 0; i < 2000L; i++) {
        EvtAddEventToQueue(&e);
        EvtGetEvent(&e, 0);
    }
    report("EvtAddEventToQueue and EvtGetEvent, 2,000");

    start();
    for (i = 0; i < 20000L; i++)
        sink += EvtEventAvail();
    report("EvtEventAvail, 20,000");

    start();
    for (i = 0; i < 20000L; i++)
        sink += (UInt32)FrmGetActiveForm();
    report("FrmGetActiveForm, 20,000");

    start();
    for (i = 0; i < 20000L; i++)
        sink += FrmGetObjectIndex(form, 1001);
    report("FrmGetObjectIndex of the second of two, 20,000");

    start();
    for (i = 0; i < 20000L; i++)
        sink += (UInt32)FrmGetObjectPtr(form, 1);
    report("FrmGetObjectPtr, 20,000");

    start();
    for (i = 0; i < 20000L; i++)
        sink += KeyCurrentState();
    report("KeyCurrentState, 20,000");

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
