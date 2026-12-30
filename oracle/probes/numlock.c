/*
 * GrfSetState with num lock: each of the eight states set after each of
 * two others, what the indicator shows pictured, and what GrfGetState
 * says. Then the pen's queue read with no stroke in it.
 */

#include "alerts.h"
#include "picture.h"

static void set(UInt16 state)
{
    Char args[24];
    Boolean caps = 9, num = 9, given = 9;
    UInt16 shift = 9;

    StrCopy(args, "state ");
    probeNumber(args + 6, state);
    probeNumber(probeResult, GrfSetState((state & 1) != 0, (state & 2) != 0, (state & 4) != 0));
    probe("GrfSetState", args, probeResult);
    picture(args);
    GrfGetState(&caps, &num, &shift, &given);
    probeNumber(probeResult, caps * 1000 + num * 100 + shift * 10 + given);
    probe("GrfGetState", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt8 states[] = {2, 0, 2, 3, 2, 6, 0, 6, 7, 1, 2, 4, 2, 7, 4, 3, 1, 3, 0, 3, 4, 7, 0};
    FormPtr form;
    PointType at;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    for (i = 0; i < sizeof states; i++)
        set(states[i]);
    alertsOpen();
    EvtFlushPenQueue();
    at.x = at.y = 77;
    ALERTS("EvtDequeuePenPoint", "none, flushed", EvtDequeuePenPoint(&at));
    probeNumber(probeResult, at.x);
    probe("x", "none, flushed", probeResult);
    probeNumber(probeResult, at.y);
    probe("y", "none, flushed", probeResult);
    alertsClose();
    probeEnd();
    return 0;
}
