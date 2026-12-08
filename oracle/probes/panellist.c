/*
 * SysCreatePanelList: what it answers, the count, the size of the handle
 * it makes, and each entry as SysDBListItemType says: its name, creator,
 * type and version, whether its ID is the one DmFindDatabase finds by the
 * name, its card, and whether it has an icon. The handle is freed after.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 count = 0xBEEF, i;
    MemHandle h = 0;
    SysDBListItemType *items;
    Boolean made;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    made = SysCreatePanelList(&count, &h);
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
            number("found", name, items[i].dbID == DmFindDatabase(0, name));
            number("card", name, items[i].cardNo);
            number("icon", name, items[i].iconP != 0);
        }
        MemHandleUnlock(h);
        MemHandleFree(h);
    }
    probeEnd();
    return 0;
}
