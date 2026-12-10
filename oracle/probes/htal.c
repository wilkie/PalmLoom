/*
 * A library of the ROM loaded, as HotSync loads its transport, the
 * PADHTAL Library ('htal', 'hpad'): SysLibFind of its name before;
 * SysLibLoad, what it answers and the reference number; SysLibFind of its
 * name after, and the number; SysLibTblEntry of it, whether there is an
 * entry, a dispatch table, globals; the dispatch table's first offset,
 * the length of the name it points to, and so how many functions. Then SysLibRemove, what it answers, and SysLibTblEntry of the
 * number after, whether there is one. Then DlkControl's
 * dlkCtlGetLANSync, as HotSync asks: what it answers, and the setting;
 * dlkCtlGetCondFilterTable, as its Conduit Setup asks, with no buffer and
 * a size of nought, then a buffer of 64 bytes: what each answers, the
 * size, and the buffer's first sixteen bytes.
 * Then DlkGetSyncInfo, every pointer given, the name and log "x" before
 * and the log's buffer 64 bytes: what it answers, the dates of the last
 * successful sync and the last, the state, the user's name, the log and
 * its length. The device has never synced.
 */

#include "probe.h"
#include <DLServer.h>

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 ref = 0xBEEF, found = 0xBEEF;
    SysLibTblEntryPtr entry;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    number("SysLibFind", "before", SysLibFind("PADHTAL Library", &found));
    number("SysLibLoad", "", SysLibLoad('htal', 'hpad', &ref));
    number("reference", "", ref);
    found = 0xBEEF;
    number("SysLibFind", "after", SysLibFind("PADHTAL Library", &found));
    number("found", "after", found);
    entry = SysLibTblEntry(ref);
    number("entry", "", entry != 0);
    if (entry) {
        UInt16 *table = (UInt16 *)entry->dispatchTblP;

        number("dispatch table", "", table != 0);
        number("globals", "", entry->globalsP != 0);
        if (table) {
            number("name offset", "", table[0]);
            number("name length", "", StrLen((Char *)table + table[0]));
            number("functions", "", (table[0] - 2) / 2);
        }
    }
    number("SysLibRemove", "", SysLibRemove(ref));
    entry = SysLibTblEntry(ref);
    number("entry", "removed", entry != 0);
    {
        UInt16 lan = 0xBEEF;

        number("DlkControl", "LAN sync", DlkControl(dlkCtlGetLANSync, &lan, 0));
        number("LAN sync", "", lan);
    }
    {
        UInt16 size = 0;
        UInt8 table[64];
        UInt16 i;

        for (i = 0; i < sizeof(table); i++)
            table[i] = 0xEE;
        number("DlkControl", "filter table, no buffer", DlkControl(dlkCtlGetCondFilterTable, 0, &size));
        number("filter table size", "no buffer", size);
        size = sizeof(table);
        number("DlkControl", "filter table", DlkControl(dlkCtlGetCondFilterTable, table, &size));
        number("filter table size", "", size);
        probeHex(probeResult, table, 16);
        probe("filter table", "", probeResult);
    }
    {
        UInt32 success = 0xBEEF, last = 0xBEEF;
        DlkSyncStateType state = (DlkSyncStateType)0xEE;
        Char name[dlkUserNameBufSize];
        Char log[64];
        Int32 length = sizeof(log);

        name[0] = 'x';
        name[1] = 0;
        log[0] = 'x';
        log[1] = 0;
        number("DlkGetSyncInfo", "", DlkGetSyncInfo(&success, &last, &state, name, log, &length));
        number("successful sync", "", (Int32)success);
        number("last sync", "", (Int32)last);
        number("state", "", state);
        probe("user name", "", name);
        probe("log", "", log);
        number("log length", "", length);
    }
    probeEnd();
    return 0;
}
