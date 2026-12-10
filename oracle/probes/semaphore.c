/*
 * SysResSemaphoreCreate, as HotSync makes one when it starts, and
 * SysResSemaphoreDelete, as it lets it go: two made, with a nil tag, what
 * each answers and whether its ID is not nought, and whether the two are
 * the same; one reserved and released; each deleted, what each answers.
 * Then one with a tag, 'PLtg': what it answers, whether it is made, and
 * whether the tag is left as it was; deleted.
 * IDs are the kernel's, recorded only as nought or not.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 one = 0, two = 0, three = 0, tag = 'PLtg';

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    number("SysResSemaphoreCreate", "one", SysResSemaphoreCreate(&one, 0));
    number("made", "one", one != 0);
    number("SysResSemaphoreCreate", "two", SysResSemaphoreCreate(&two, 0));
    number("made", "two", two != 0);
    number("the same", "", one == two);
    number("SysResSemaphoreReserve", "one", SysResSemaphoreReserve(one, 0, -1));
    number("SysResSemaphoreRelease", "one", SysResSemaphoreRelease(one));
    number("SysResSemaphoreDelete", "one", SysResSemaphoreDelete(one));
    number("SysResSemaphoreDelete", "two", SysResSemaphoreDelete(two));
    number("SysResSemaphoreCreate", "tagged", SysResSemaphoreCreate(&three, &tag));
    number("made", "tagged", three != 0);
    number("tag", "tagged", tag == 'PLtg');
    number("SysResSemaphoreDelete", "tagged", SysResSemaphoreDelete(three));
    probeEnd();
    return 0;
}
