/*
 * As trapcost, of the loop a game spins in: EvtGetEvent with no wait and
 * nothing queued, a nil event; SysHandleEvent, MenuHandleEvent and
 * FrmDispatchEvent of it, with a form of a title and two buttons active,
 * drawn, its handler handling nothing; each 2,000 times.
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

static Boolean nothing(EventType *event)
{
    return false;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    EventType event;
    UInt16 error;
    Int32 i;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmSetEventHandler(form, nothing);
    FrmDrawForm(form);
    /* Whatever the form's drawing queued, taken. */
    do
        EvtGetEvent(&event, 0);
    while (event.eType != nilEvent);
    MemSet(&event, sizeof event, 0);

    start();
    for (i = 0; i < 2000; i++)
        EvtGetEvent(&event, 0);
    report("EvtGetEvent, no wait and nothing queued, 2,000");
    probeNumber(probeResult, event.eType);
    probe("event", "the last", probeResult);

    MemSet(&event, sizeof event, 0);
    start();
    for (i = 0; i < 2000; i++)
        SysHandleEvent(&event);
    report("SysHandleEvent of a nil event, 2,000");

    start();
    for (i = 0; i < 2000; i++)
        MenuHandleEvent(0, &event, &error);
    report("MenuHandleEvent of a nil event, 2,000");

    start();
    for (i = 0; i < 2000; i++)
        FrmDispatchEvent(&event);
    report("FrmDispatchEvent of a nil event, 2,000");

    start();
    for (i = 0; i < 2000; i++)
        FrmHandleEvent(form, &event);
    report("FrmHandleEvent of a nil event, 2,000");

    start();
    for (i = 0; i < 2000; i++)
        ;
    report("the loop alone, 2,000");
    probeEnd();
    return 0;
}
