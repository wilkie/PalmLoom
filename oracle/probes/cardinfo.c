/*
 * MemCardInfo's every answer, the card's names by their lengths and
 * CRC-32s, of the ROM's; its free bytes less those of the RAM's heaps; and of
 * nothing wanted. What is on a second card, there being none; MemCardInfo
 * of it is a fatal error, "Invalid Card #" (seen). And SndDoCmd's note on and frequency on, which the program does not wait
 * for: their errors, and the ticks they and what follows take.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void text(const Char *args, const Char *of)
{
    UInt32 crc = crc32((const UInt8 *)of, StrLen(of));

    number("length", args, StrLen(of));
    probeHex(probeResult, (UInt8 *)&crc, 4);
    probe("crc", args, probeResult);
}

static void sound(const Char *name, UInt8 kind, Int32 p1, UInt16 p2, UInt16 p3)
{
    SndCommandType command;
    UInt32 from;
    Err err;

    command.cmd = kind;
    command.param1 = p1;
    command.param2 = p2;
    command.param3 = p3;
    SysTaskDelay(2);
    from = TimGetTicks();
    err = SndDoCmd(0, &command, false);
    from = TimGetTicks() - from;
    number("SndDoCmd", name, err);
    number("ticks", name, from);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Char name[32], maker[32];
    UInt16 version = 9, i;
    UInt32 date = 9, rom = 9, ram = 9, left = 9, sum = 0, most, one;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    number("MemCardInfo", "0", MemCardInfo(0, name, maker, &version, &date, &rom, &ram, &left));
    text("name", name);
    text("maker", maker);
    number("version", "", version);
    number("date", "", date);
    number("rom", "", rom);
    number("ram", "", ram);
    for (i = 0; i < MemNumRAMHeaps(0); i++) {
        MemHeapFreeBytes(MemHeapID(0, i), &one, &most);
        sum += one;
    }
    number("free, less the heaps'", "", left - sum);
    number("MemCardInfo", "0, nothing", MemCardInfo(0, 0, 0, 0, 0, 0, 0, 0));
    number("DmNumDatabases", "1", DmNumDatabases(1));
    number("DmGetDatabase", "1", DmGetDatabase(1, 0));
    number("DmFindDatabase", "1", DmFindDatabase(1, "MemoDB"));
    number("MemNumHeaps", "1", MemNumHeaps(1));
    number("MemNumRAMHeaps", "1", MemNumRAMHeaps(1));
    picture("nothing");
    sound("frequency on", 3, 440, 300, 64);
    sound("quiet", 4, 0, 0, 0);
    sound("frequency on, no length", 3, 440, 0, 64);
    sound("frequency on, silent", 3, 440, 300, 0);
    sound("note on", 2, 60, 300, 64);
    sound("a tone after", 1, 440, 100, 64);
    sound("frequency on again", 3, 440, 300, 64);
    sound("a tone in it", 1, 880, 100, 64);
    sound("none", 9, 0, 0, 0);
    probeEnd();
    return 0;
}
