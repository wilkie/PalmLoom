/*
 * A time typed into the system's Set Time, called by the probe with keys
 * queued before it, of 11:00 to 12:00: digits, a and p, a backspace, a
 * letter, the next field's, N here, and the linefeed, L; in 12 hours and
 * in 24. Each pictured, then OK tapped, but the linefeed's, OK itself:
 * what it answers, and the times. Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void typed(const Char *keys)
{
    TimeType start, end;
    const Char *key;

    start.hours = 11;
    start.minutes = 0;
    end.hours = 12;
    end.minutes = 0;
    for (key = keys; *key; key++) {
        if (*key == 'N')
            EvtEnqueueKey(nextFieldChr, 0, 0);
        else if (*key == 'L')
            EvtEnqueueKey(linefeedChr, 0, 0);
        else
            EvtEnqueueKey(*key == 'B' ? backspaceChr : *key, 0, 0);
    }
    if (!StrChr(keys, 'L')) {
        pictureLater(keys, 800);
        probe("pen", "tap 25 148 after 1300", "200");
    }
    number("SelectTimeV33", keys, SelectTimeV33(&start, &end, false, "Set Time", 8));
    number("start", keys, start.hours * 100 + start.minutes);
    number("end", keys, end.hours * 100 + end.minutes);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char *const twelve[] = {
        "9", "93", "930", "930p", "9305", "12", "123", "1245", "1p", "12a",
        "045", "2", "B", "B2", "iL", "7L", "N", "N1", "N15", "N15a", "N3",
        "NN5", "1147", "115", "p"
    };
    static const Char *const hours24[] = {
        "1", "17", "174", "1745", "24", "235", "05", "9p"
    };
    UInt16 index;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    for (index = 0; index < sizeof(twelve) / sizeof(twelve[0]); index++)
        typed(twelve[index]);
    PrefSetPreference(prefTimeFormat, tfColon24h);
    for (index = 0; index < sizeof(hours24) / sizeof(hours24[0]); index++)
        typed(hours24[index]);
    picture("after");

    probeEnd();
    return 0;
}
