/*
 * The Graffiti shortcuts changed: GrfAddMacro of new names, an empty one
 * and one there is; GrfDeleteMacro of the last, the first, one in the
 * middle and none; what GrfGetMacro and GrfGetMacroName give after, with
 * too little room, and of a name that only begins others; the table's
 * bytes by size and CRC after each; GrfGetAndExpandMacro. Then
 * SysBatteryInfo's thresholds set, and SysBatteryDialog with the battery
 * full, which shows nothing.
 */

#include "alerts.h"

extern UInt16 batteryInfo(Boolean set, UInt16 *warn, UInt16 *critical, Int16 *ticks, UInt8 *kind,
                          Boolean *plugged, UInt8 *percent)
    SYS_TRAP(0xA324);
extern Err expand(Char *name, UInt8 *data, UInt16 *length)
    SYS_TRAP(sysTrapGrfGetAndExpandMacro);
extern void batteryDialog(void)
    SYS_TRAP(sysTrapSysBatteryDialog);

/* CRC-32, as picture.h has it. */
static UInt32 crc32(const UInt8 *bytes, UInt32 length)
{
    UInt32 crc = 0xFFFFFFFFUL, i;
    Int16 bit;

    for (i = 0; i < length; i++) {
        crc ^= bytes[i];
        for (bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ (0xEDB88320UL & (0 - (crc & 1)));
    }
    return ~crc;
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* The table in its database, and the database's numbers. */
static void table(const Char *args)
{
    LocalID id = DmFindDatabase(0, "Graffiti ShortCuts");
    DmOpenRef db;
    MemHandle h;
    UInt8 *bytes;
    UInt32 number_, dated;
    Char *p;

    DmDatabaseInfo(0, id, 0, 0, 0, 0, &dated, 0, &number_, 0, 0, 0, 0);
    p = probeNumber(probeResult, number_);
    *p++ = ' ';
    p = probeNumber(p, dated > TimGetSeconds() - 60);
    db = DmOpenDatabase(0, id, dmModeReadOnly);
    h = DmGet1Resource('macr', 10000);
    bytes = MemHandleLock(h);
    *p++ = ' ';
    p = probeNumber(p, MemHandleSize(h));
    *p++ = ' ';
    p = probeNumber(p, crc32(bytes, MemHandleSize(h)));
    *p++ = ' ';
    p = probeNumber(p, *(UInt16 *)(bytes + 2));
    *p++ = ' ';
    probeNumber(p, *(UInt16 *)(bytes + *(UInt16 *)(bytes + 2)));
    probe("table", args, probeResult);
    MemHandleUnlock(h);
    DmReleaseResource(h);
    DmCloseDatabase(db);
}

static void get(const Char *name, UInt16 room)
{
    UInt8 data[80];
    Char args[24], *p;
    UInt16 length = room;

    StrCopy(args, name);
    p = args + StrLen(args);
    *p++ = ' ';
    probeNumber(p, room);
    MemSet(data, sizeof data, 0);
    p = probeNumber(probeResult, GrfGetMacro((Char *)name, data, &length));
    *p++ = ' ';
    p = probeNumber(p, length);
    *p++ = ' ';
    if (name[0] == 'z' || room == 1)
        StrCopy(p, (Char *)data);
    else
        probeNumber(p, crc32(data, sizeof data));
    probe("GrfGetMacro", args, probeResult);
}

static void last(const Char *args, UInt16 index)
{
    Char name[40];

    StrCopy(name, "-");
    number("GrfGetMacroName", args, GrfGetMacroName(index, name));
    if (index > 17)
        probe("name", args, name);
}

static void expanded(const Char *name)
{
    UInt8 data[80];
    UInt16 length = sizeof data;
    Char *p;

    MemSet(data, sizeof data, 0);
    p = probeNumber(probeResult, expand((Char *)name, data, &length));
    *p++ = ' ';
    p = probeNumber(p, length);
    *p++ = ' ';
    StrCopy(p, (Char *)data);
    probe("GrfGetAndExpandMacro", name, probeResult);
}

static void battery(const Char *args)
{
    UInt16 warn, critical;
    Int16 ticks;
    UInt8 kind;
    Char *p;

    batteryInfo(false, &warn, &critical, &ticks, &kind, 0, 0);
    p = probeNumber(probeResult, warn);
    *p++ = ' ';
    p = probeNumber(p, critical);
    *p++ = ' ';
    /* The ticks go down by one a tick. */
    p = probeNumber(p, ((Int32)ticks + 100) / 200);
    *p++ = ' ';
    probeNumber(p, kind);
    probe("SysBatteryInfo", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 warn, critical;
    Int16 ticks;
    UInt8 kind, percent;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    alertsOpen();
    table("at first");
    get("zz", 20);
    get("d", 20);
    get("", 20);
    get("ds", 1);
    get("ds", 0);
    ALERTS("GrfAddMacro", "zz", GrfAddMacro("zz", (UInt8 *)"Hello", 5));
    table("zz added");
    get("zz", 20);
    get("zz", 3);
    last("18", 18);
    last("19", 19);
    ALERTS("GrfAddMacro", "zebra", GrfAddMacro("zebra", (UInt8 *)"stripe", 6));
    ALERTS("GrfAddMacro", "zz again", GrfAddMacro("zz", (UInt8 *)"Second", 6));
    ALERTS("GrfAddMacro", "nothing", GrfAddMacro("zn", (UInt8 *)"", 0));
    table("three more");
    get("zz", 20);
    get("zebra", 20);
    get("zebr", 20);
    get("zn", 20);
    ALERTS("GrfAddMacro", "stamps", GrfAddMacro("zs", (UInt8 *)"@DTS", 4));
    ALERTS("GrfAddMacro", "stamps", GrfAddMacro("zt", (UInt8 *)"@at TS", 6));
    expanded("zs");
    expanded("zt");
    expanded("ds");
    expanded("ts");
    expanded("zz");
    expanded("zn");
    expanded("zq");
    ALERTS("GrfDeleteMacro", "past the last", GrfDeleteMacro(24));
    ALERTS("GrfDeleteMacro", "18", GrfDeleteMacro(18));
    table("18 deleted");
    get("zz", 20);
    ALERTS("GrfDeleteMacro", "the last", GrfDeleteMacro(22));
    table("the last deleted");
    ALERTS("GrfDeleteMacro", "0", GrfDeleteMacro(0));
    table("0 deleted");
    get("ds", 20);
    last("18", 18);
    last("20", 20);
    last("21", 21);
    ALERTS("GrfAddMacro", "after", GrfAddMacro("zx", (UInt8 *)"after", 5));
    table("one added after");
    get("zx", 20);

    battery("at first");
    warn = 190;
    critical = 100;
    ticks = 1300;
    kind = 1;
    ALERTS("SysBatteryInfo", "set", batteryInfo(true, &warn, &critical, &ticks, &kind, 0, &percent) > 210);
    number("SysBatteryInfo", "warning as set", warn);
    number("SysBatteryInfo", "critical as set", critical);
    battery("set");
    warn = 205;
    ALERTS("SysBatteryInfo", "one set", batteryInfo(true, &warn, 0, 0, 0, 0, 0) > 210);
    battery("one set");
    ALERTS("SysBatteryDialog", "", (batteryDialog(), 0));
    battery("after its dialog");
    alertsClose();
    probeEnd();
    return 0;
}
