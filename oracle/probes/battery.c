/*
 * SysBatteryInfo, as the Launcher asks it to draw its battery gauge:
 * every answer read, set false, twice; then with all pointers nil; with
 * only the percent's, as the Launcher asks; SysBatteryInfoV20; then
 * 100 and 150 ticks after the start, waiting in EvtGetEvent, either side
 * of the emulator's battery first being read: by every second tick, 130
 * ticks after on the release ROM, 121 on the debug ROM, at its tick 1094
 * on both. Max ticks by whether written only: the two ROMs differ,
 * 5036 and 5028.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void read(const Char *step)
{
    UInt16 warn = 0xEEEE, critical = 0xEEEE, volts;
    Int16 ticks = -2;
    SysBatteryKind kind = (SysBatteryKind)0xEE;
    Boolean plugged = 0xEE;
    UInt8 percent = 0xEE;

    volts = SysBatteryInfo(false, &warn, &critical, &ticks, &kind, &plugged, &percent);
    number("volts", step, volts);
    number("warn", step, warn);
    number("critical", step, critical);
    number("max ticks written", step, ticks != -2);
    number("kind", step, kind);
    number("plugged in", step, plugged);
    number("percent", step, percent);
}

/* Waits in EvtGetEvent till so many ticks have passed since the start;
 * the volts and percent then. */
static void waited(UInt32 start, UInt32 ticks)
{
    EventType e;
    UInt8 percent = 0xEE;
    Char step[12];

    while (TimGetTicks() - start < ticks)
        EvtGetEvent(&e, 5);
    StrIToA(step, ticks);
    number("volts after ticks", step, SysBatteryInfo(false, 0, 0, 0, 0, 0, &percent));
    number("percent after ticks", step, percent);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 start = TimGetTicks();

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    read("first");
    read("again");
    number("volts", "nil", SysBatteryInfo(false, 0, 0, 0, 0, 0, 0));
    {
        UInt8 percent = 0xEE;

        number("volts", "percent only", SysBatteryInfo(false, 0, 0, 0, 0, 0, &percent));
        number("percent", "percent only", percent);
    }
    number("volts", "v20", SysBatteryInfoV20(false, 0, 0, 0, 0, 0));
    waited(start, 100);
    waited(start, 150);
    probeEnd();
    return 0;
}
