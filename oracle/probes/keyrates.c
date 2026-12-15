/*
 * KeyRates: the rates the reset leaves, then rates set, the error, and
 * what is read back; and a key held is not asked for here.
 */

#include "probe.h"

static void show(const Char *name, Err err)
{
    UInt16 initial = 0xAAAA, period = 0xAAAA, doubleTap = 0xAAAA;
    Boolean ahead = 0xAA;
    Char text[80], *end = text;

    end = probeNumber(end, err);
    *end++ = ' ';
    end = probeNumber(end, KeyRates(false, &initial, &period, &doubleTap, &ahead));
    *end++ = ' ';
    end = probeNumber(end, initial);
    *end++ = ' ';
    end = probeNumber(end, period);
    *end++ = ' ';
    end = probeNumber(end, doubleTap);
    *end++ = ' ';
    probeNumber(end, ahead);
    probe("rates", name, text);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 initial = 10, period = 3, doubleTap = 20;
    Boolean ahead = true;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    show("as the reset leaves them", 0);
    show("set 10 3 20 1", KeyRates(true, &initial, &period, &doubleTap, &ahead));
    initial = 0;
    period = 0;
    doubleTap = 0;
    ahead = false;
    show("set 0 0 0 0", KeyRates(true, &initial, &period, &doubleTap, &ahead));
    probeEnd();
    return 0;
}
