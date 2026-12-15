/*
 * SndDoCmd, as games make their tones: sndCmdFreqDurationAmp of each
 * loudness, length and pitch, waited for and not, and sndCmdQuiet; its
 * answer and the ticks it took.
 */

#include "probe.h"

static void sound(const Char *name, UInt8 command, Int32 freq, UInt16 ms, UInt16 amp, Boolean noWait)
{
    SndCommandType c;
    UInt32 before;
    Err err;
    Char *p;

    c.cmd = command;
    c.reserved = 0;
    c.param1 = freq;
    c.param2 = ms;
    c.param3 = amp;
    before = TimGetTicks();
    err = SndDoCmd(0, &c, noWait);
    p = probeNumber(probeResult, err);
    *p++ = ' ';
    probeNumber(p, (Int32)(TimGetTicks() - before));
    probe("SndDoCmd", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    sound("tone 1000 Hz 100 ms silent", sndCmdFreqDurationAmp, 1000, 100, 0, false);
    sound("tone 1000 Hz 100 ms loud", sndCmdFreqDurationAmp, 1000, 100, sndMaxAmp, false);
    sound("tone 440 Hz 300 ms loud", sndCmdFreqDurationAmp, 440, 300, sndMaxAmp, false);
    sound("tone 1000 Hz 100 ms not waited", sndCmdFreqDurationAmp, 1000, 100, sndMaxAmp, true);
    sound("quiet", sndCmdQuiet, 0, 0, 0, false);
    sound("tone 0 Hz 100 ms", sndCmdFreqDurationAmp, 0, 100, sndMaxAmp, false);
    sound("tone 1000 Hz 0 ms", sndCmdFreqDurationAmp, 1000, 0, sndMaxAmp, false);
    sound("tone 1000 Hz 25 ms", sndCmdFreqDurationAmp, 1000, 25, sndMaxAmp, false);
    sound("tone 1000 Hz 5 ms", sndCmdFreqDurationAmp, 1000, 5, sndMaxAmp, false);
    sound("tone 1000 Hz 15 ms", sndCmdFreqDurationAmp, 1000, 15, sndMaxAmp, false);
    sound("tone 1000 Hz 99 ms", sndCmdFreqDurationAmp, 1000, 99, sndMaxAmp, false);
    sound("tone 1000 Hz 100 ms amp 1", sndCmdFreqDurationAmp, 1000, 100, 1, false);
    sound("tone 1000 Hz 100 ms amp 2", sndCmdFreqDurationAmp, 1000, 100, 2, false);
    sound("tone 1000 Hz 100 ms amp 4", sndCmdFreqDurationAmp, 1000, 100, 4, false);
    sound("tone 1000 Hz 100 ms amp 8", sndCmdFreqDurationAmp, 1000, 100, 8, false);
    sound("tone 1000 Hz 100 ms amp 16", sndCmdFreqDurationAmp, 1000, 100, 16, false);
    sound("tone 1000 Hz 100 ms amp 32", sndCmdFreqDurationAmp, 1000, 100, 32, false);
    sound("tone 1000 Hz 100 ms amp 63", sndCmdFreqDurationAmp, 1000, 100, 63, false);
    sound("tone 1000 Hz 100 ms amp 200", sndCmdFreqDurationAmp, 1000, 100, 200, false);
    sound("tone 20000 Hz 100 ms", sndCmdFreqDurationAmp, 20000, 100, sndMaxAmp, false);
    probeEnd();
    return 0;
}
