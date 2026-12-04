/*
 * The Feature Manager: what the system says of itself, and features a
 * program registers.
 *
 * * `system`: FtrGet of the system's features, 0 to 24: the error, and the
 *   value where there is one. Number 1 is the ROM's version.
 * * `library`: the two features the RAM table has that are not the
 *   system's, the net library's and the infrared library's.
 * * `none`: a creator no one has registered.
 * * `own`: FtrSet, FtrGet, set again, FtrUnregister, and each again after.
 * * `rom table`, `ram table`: FtrGetByIndex until it fails. The ROM
 *   table's values are recorded; the RAM table's are not, some being
 *   addresses.
 */

#include "probe.h"

#define OWN 0x504C7062UL /* PLpb */

static Char *hex32(Char *out, UInt32 value)
{
    UInt8 bytes[4];

    bytes[0] = (UInt8)(value >> 24);
    bytes[1] = (UInt8)(value >> 16);
    bytes[2] = (UInt8)(value >> 8);
    bytes[3] = (UInt8)value;
    return probeHex(out, bytes, 4);
}

static Char *fourcc(Char *out, UInt32 value)
{
    Int16 i;

    for (i = 0; i < 4; i++) {
        UInt8 byte = (UInt8)(value >> (24 - 8 * i));

        *out++ = (byte >= 0x20 && byte < 0x7F) ? (Char)byte : '?';
    }
    *out = 0;
    return out;
}

/* FtrGet's answer: the error, and the value where there is none. */
static void get(const Char *function, const Char *args, UInt32 creator, UInt16 num)
{
    UInt32 value = 0xDEADBEEFUL;
    Err err = FtrGet(creator, num, &value);
    Char *p = probeNumber(probeResult, err);

    *p++ = ' ';
    hex32(p, value);
    probe(function, args, probeResult);
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void table(const Char *function, Boolean rom)
{
    UInt16 index;
    Char args[8];

    for (index = 0; index < 64; index++) {
        UInt32 creator = 0, value = 0;
        UInt16 num = 0;
        Err err = FtrGetByIndex(index, rom, &creator, &num, &value);
        Char *p;

        probeNumber(args, index);
        if (err) {
            number(function, args, err);
            break;
        }
        p = fourcc(probeResult, creator);
        *p++ = ' ';
        p = probeNumber(p, num);
        if (rom) {
            *p++ = ' ';
            hex32(p, value);
        }
        probe(function, args, probeResult);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 num;
    Char args[8];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("system");
    for (num = 0; num <= 24; num++) {
        probeNumber(args, num);
        get("system", args, sysFtrCreator, num);
    }

    probeNote("libraries");
    get("library", "netl 0", 0x6E65746CUL, 0);
    get("library", "irda 0", 0x69726461UL, 0);

    probeNote("none");
    get("none", "zzzz 1", 0x7A7A7A7AUL, 1);

    probeNote("own");
    get("own", "get, before any", OWN, 1);
    number("own", "set 1", FtrSet(OWN, 1, 0x12345678UL));
    get("own", "get 1", OWN, 1);
    get("own", "get 2", OWN, 2);
    number("own", "set 1 again", FtrSet(OWN, 1, 9));
    get("own", "get 1, set again", OWN, 1);
    number("own", "set 0", FtrSet(OWN, 0, 7));
    get("own", "get 0", OWN, 0);
    number("own", "unregister 1", FtrUnregister(OWN, 1));
    get("own", "get 1, unregistered", OWN, 1);
    get("own", "get 0, 1 unregistered", OWN, 0);
    number("own", "unregister 1 again", FtrUnregister(OWN, 1));
    number("own", "unregister 0", FtrUnregister(OWN, 0));
    number("own", "unregister the ROM's version", FtrUnregister(sysFtrCreator, sysFtrNumROMVersion));
    get("own", "the ROM's version, after", sysFtrCreator, sysFtrNumROMVersion);

    probeNote("tables");
    table("rom table", true);
    table("ram table", false);

    probeEnd();
    return 0;
}
