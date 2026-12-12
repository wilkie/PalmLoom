/*
 * The Net library's settings, as the Network panel sets them on leaving:
 * each call it makes, in its order and with its values, and the error
 * each answers. NetLibSettingSet of 0, 9, 1 and 2; NetLibIFSettingSet of the
 * PPP interface, 'ppp_' 0, of 0, 0x10, 0x11, 0x23, 0x12, 0x1C, 0x0C (the
 * service's name), 0x0D and 0x1004; NetLibIFAttach of 'ppp_' 0 and
 * 'loop' 0. Net Prefs before and after: its records, its modification
 * number and its size.
 */

#include "probe.h"
#include <NetMgr.h>

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static UInt16 ref;

static void netPrefs(const Char *when)
{
    LocalID id = DmFindDatabase(0, "Net Prefs");
    UInt32 records = 0, bytes = 0, data = 0;
    UInt32 modification = 0;

    if (!id) {
        probe("net prefs", when, "none");
        return;
    }
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &modification, 0, 0, 0, 0);
    DmDatabaseSize(0, id, &records, &bytes, &data);
    number("records", when, records);
    number("modification", when, modification);
    number("data bytes", when, data);
}

static void setting(UInt16 which, const void *value, UInt16 length)
{
    Char args[12];

    probeNumber(args, which);
    number("setting", args, NetLibSettingSet(ref, which, (void *)value, length));
}

static void ifSetting(UInt16 which, const void *value, UInt16 length)
{
    Char args[12];

    probeNumber(args, which);
    number("ppp setting", args, NetLibIFSettingSet(ref, 'ppp_', 0, which, (void *)value, length));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt8 all[4] = {0xFF, 0xFF, 0xFF, 0xFF}, none[4] = {0, 0, 0, 0};
    static const UInt8 ninety[2] = {0x00, 0x5A}, one = 1, zero = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    SysLibFind("Net.lib", &ref);
    netPrefs("before");
    setting(0, 0, 0);
    ifSetting(0, 0, 0);
    setting(9, all, 4);
    ifSetting(0x10, ninety, 2);
    ifSetting(0x11, &one, 1);
    ifSetting(0x23, &one, 1);
    setting(1, none, 4);
    setting(2, none, 4);
    ifSetting(0x12, &one, 1);
    number("attach", "ppp_", NetLibIFAttach(ref, 'ppp_', 0, 200));
    number("attach", "loop", NetLibIFAttach(ref, 'loop', 0, 200));
    ifSetting(0x1C, &one, 1);
    ifSetting(0x0C, "Aimnet", 7);
    ifSetting(0x0D, &zero, 1);
    ifSetting(0x1004, &one, 1);
    netPrefs("after");
    probeEnd();
    return 0;
}
