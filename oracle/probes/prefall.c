/*
 * Every choice of the system's preferences: PrefGetPreference of each,
 * PrefSetPreference of each but the version, each read back, and the
 * others with it; the block they are kept in after, Saved Preferences'
 * psys 0; choices there are none of; PrefSetPreferences over the whole
 * first part. Number formats there are none of, and a font defined under
 * an ID below 128.
 */

#include "alerts.h"

extern UInt32 prefGet(UInt8 choice)
    SYS_TRAP(sysTrapPrefGetPreference);
extern void prefSet(UInt8 choice, UInt32 value)
    SYS_TRAP(sysTrapPrefSetPreference);
extern void separators(UInt8 format, Char *thousands, Char *point)
    SYS_TRAP(sysTrapLocGetNumberSeparators);
extern Err defineFont(UInt8 font, void *at)
    SYS_TRAP(sysTrapFntDefineFont);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void hex(const Char *function, const Char *args, const UInt8 *bytes, UInt16 count)
{
    static const Char digits[] = "0123456789ABCDEF";
    Char *p = probeResult;
    UInt16 i;

    for (i = 0; i < count; i++) {
        *p++ = digits[bytes[i] >> 4];
        *p++ = digits[bytes[i] & 15];
    }
    *p = 0;
    probe(function, args, probeResult);
}

/* The block, in two lines. */
static void block(const Char *args)
{
    DmOpenRef db = PrefOpenPreferenceDB(true);
    MemHandle h = DmGet1Resource('psys', 0);
    UInt8 *bytes = MemHandleLock(h);

    hex("block", args, bytes, 38);
    hex("block's rest", args, bytes + 38, 38);
    MemHandleUnlock(h);
    DmReleaseResource(h);
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt32 values[] = {
        4, 5, 1, 8, 1, 3, 2, 0x103, 1, 0, 0x100, 1, 1, 7, 7, 9, 5, 0x12345678, 6, 0x2222,
        'aaaa', 'bbbb', 'cccc', 'dddd', 'eeee', 'ffff', 'gggg', 'hhhh', 'iiii', 1,
        0, 33, 0x10000, 2, 3, 0x4444, 0x55667788, 1, 1
    };
    UInt8 kept[80];
    UInt32 were[37];
    Char args[12], thousands, point;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    alertsOpen();
    block("at first");
    for (i = 0; i < 40; i++) {
        probeNumber(args, i);
        if (i < 37)
            were[i] = prefGet(i);
        number("PrefGetPreference", args, prefGet(i));
    }
    for (i = 1; i < 39; i++) {
        probeNumber(args, i);
        prefSet(i, values[i]);
        number("set", args, prefGet(i));
    }
    block("each set");
    for (i = 0; i < 37; i++) {
        probeNumber(args, i);
        number("after all", args, prefGet(i));
    }
    PrefGetPreferences((SystemPreferencesPtr)kept);
    hex("PrefGetPreferences", "", kept, 18);
    for (i = 2; i < 18; i++)
        kept[i] = i == 16 ? 0 : i & 3;
    PrefSetPreferences((SystemPreferencesPtr)kept);
    block("the first part set");
    for (i = 0; i < 20; i++) {
        probeNumber(args, i);
        number("after the first part", args, prefGet(i));
    }
    for (i = 1; i < 37; i++)
        prefSet(i, were[i]);
    block("put back");
    for (i = 5; i < 8; i++) {
        probeNumber(args, i);
        thousands = point = '-';
        separators(i, &thousands, &point);
        number("LocGetNumberSeparators", args, thousands * 256L + point);
    }
    ALERTS("FntDefineFont", "5", defineFont(5, kept));
    alertsClose();
    probeEnd();
    return 0;
}
