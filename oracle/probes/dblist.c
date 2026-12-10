/*
 * SysCreateDataBaseList of applications, 'appl' of any creator, their
 * names looked up: what it answers, the count, the size of the handle it
 * makes, and each entry as SysDBListItemType says: its name, creator,
 * type and version, whether it has an ID, its card, and whether it has an
 * icon. The handle is freed after. Then one not looked up, of 'htal',
 * HotSync's transport libraries, as HotSync makes it.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void list(const Char *which, UInt32 type, Boolean lookup)
{
    UInt16 count = 0xBEEF, i;
    MemHandle h = 0;
    SysDBListItemType *items;
    Boolean made;

    probeNote(which);
    made = SysCreateDataBaseList(type, 0, &count, &h, lookup);
    number("made", "", made);
    number("count", "", count);
    if (h) {
        number("size", "", (Int32)MemHandleSize(h));
        items = (SysDBListItemType *)MemHandleLock(h);
        for (i = 0; i < count; i++) {
            const Char *name = items[i].name;

            probe("name", "", name);
            probeHex(probeResult, (const UInt8 *)&items[i].creator, 4);
            probe("creator", name, probeResult);
            probeHex(probeResult, (const UInt8 *)&items[i].type, 4);
            probe("type", name, probeResult);
            number("version", name, items[i].version);
            number("found", name, items[i].dbID != 0);
            number("card", name, items[i].cardNo);
            number("icon", name, items[i].iconP != 0);
        }
        MemHandleUnlock(h);
        MemHandleFree(h);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    list("named", 'appl', true);
    list("htal", 'htal', false);
    probeEnd();
    return 0;
}
