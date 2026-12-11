/*
 * The Alarm Manager's AlmGetAlarm and AlmSetAlarm, of the probe's own
 * database and of another: with none set, what is answered and what the
 * reference is left; an alarm set an hour ahead, then two hours ahead
 * and quiet, each read back, the seconds as from now; one set for
 * another database beside it; each cleared with nought. No alarm is
 * left to go off.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void get(const Char *args, LocalID db, UInt32 now)
{
    UInt32 ref = 0x12345678UL;
    UInt32 at = AlmGetAlarm(0, db, &ref);

    number("AlmGetAlarm", args, at ? (Int32)(at - now) : 0);
    number("AlmGetAlarm ref", args, (Int32)ref);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 card;
    LocalID self, other;
    UInt32 now;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    SysCurAppDatabase(&card, &self);
    other = DmFindDatabase(0, "MemoDB");
    now = TimGetSeconds();
    number("other found", "", other != 0);

    get("none", self, now);
    number("AlmSetAlarm", "hour", AlmSetAlarm(0, self, 0xABCDUL, now + 3600, false));
    get("hour", self, now);
    number("AlmSetAlarm", "two hours quiet", AlmSetAlarm(0, self, 0x55UL, now + 7200, true));
    get("two hours", self, now);
    get("other none", other, now);
    number("AlmSetAlarm", "other", AlmSetAlarm(0, other, 7UL, now + 5400, false));
    get("other", other, now);
    get("self beside other", self, now);
    number("AlmSetAlarm", "clear", AlmSetAlarm(0, self, 0x99UL, 0, false));
    get("cleared", self, now);
    get("other after", other, now);
    number("AlmSetAlarm", "clear other", AlmSetAlarm(0, other, 0, 0, false));
    get("other cleared", other, now);
    number("AlmSetAlarm", "clear again", AlmSetAlarm(0, self, 0, 0, false));
    probeEnd();
    return 0;
}
