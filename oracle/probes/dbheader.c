/*
 * A database's ID locked as a pointer, as the Launcher reads a program's
 * version where it has no version resource: MemLocalIDToLockedPtr of the
 * probe's own database's ID, whether a pointer comes, its header's name,
 * attributes, version, app info and sort info IDs, type and creator from
 * it; and MemPtrUnlock's error.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 card = 0;
    LocalID id = 0;
    UInt8 *header;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    SysCurAppDatabase(&card, &id);
    header = MemLocalIDToLockedPtr(id, card);
    number("pointer", "", header != 0);
    if (header) {
        probe("name", "", (Char *)header);
        number("attributes", "", *(UInt16 *)(header + 32));
        number("version", "", *(UInt16 *)(header + 34));
        number("app info", "", *(UInt32 *)(header + 52));
        number("sort info", "", *(UInt32 *)(header + 56));
        probeHex(probeResult, header + 60, 8);
        probe("type creator", "", probeResult);
        number("unlocked", "", MemPtrUnlock(header));
    }
    probeEnd();
    return 0;
}
