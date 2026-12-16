/*
 * The DragonBall's LCD controller's registers, as the MC68328's manual
 * places them, read as Palm OS 3.0 leaves them; then each of those
 * MineSweeper writes, written with another value and read back, and put
 * back as it was; LSSA, the screen's address (read by lcdaddress),
 * written with another and read back as a long.
 */

#include "probe.h"

#define REG8(a) (*(volatile UInt8 *)(a))
#define REG16(a) (*(volatile UInt16 *)(a))

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

typedef struct {
    const Char *name;
    UInt32 at;
    Boolean word;
    UInt16 other;
} Register;

static const Register registers[] = {
    {"LVPW", 0xFFFFFA05L, false, 20},
    {"LXMAX", 0xFFFFFA08L, true, 0},
    {"LYMAX", 0xFFFFFA0AL, true, 0},
    {"LCXP", 0xFFFFFA18L, true, 0},
    {"LCYP", 0xFFFFFA1AL, true, 0},
    {"LCWCH", 0xFFFFFA1CL, true, 0},
    {"LBLKC", 0xFFFFFA1FL, false, 0},
    {"LPICF", 0xFFFFFA20L, false, 1},
    {"LPOLCF", 0xFFFFFA21L, false, 0},
    {"LACDRC", 0xFFFFFA23L, false, 0},
    {"LPXCD", 0xFFFFFA25L, false, 0},
    {"LCKCON", 0xFFFFFA27L, false, 0x58},
    {"LLBAR", 0xFFFFFA29L, false, 20},
    {"LOTCR", 0xFFFFFA2BL, false, 0},
    {"LPOSR", 0xFFFFFA2DL, false, 3},
    {"LFRCM", 0xFFFFFA31L, false, 0xB9},
    {"LGPMR", 0xFFFFFA32L, true, 0x1234},
};

#define COUNT (sizeof(registers) / sizeof(registers[0]))

static UInt16 readRegister(const Register *r)
{
    return r->word ? REG16(r->at) : REG8(r->at);
}

static void writeRegister(const Register *r, UInt16 value)
{
    if (r->word)
        REG16(r->at) = value;
    else
        REG8(r->at) = (UInt8)value;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    for (i = 0; i < COUNT; i++)
        number("register", registers[i].name, readRegister(&registers[i]));
    for (i = 0; i < COUNT; i++) {
        const Register *r = &registers[i];
        UInt16 was;
        UInt16 back;

        if (!r->other)
            continue;
        was = readRegister(r);
        writeRegister(r, r->other);
        back = readRegister(r);
        writeRegister(r, was);
        number("written and read", r->name, back);
        number("put back", r->name, readRegister(r));
    }
    {
        volatile UInt32 *lssa = (volatile UInt32 *)0xFFFFFA00L;
        UInt32 was = *lssa;
        UInt32 back;

        *lssa = was + 0x100;
        back = *lssa;
        *lssa = was;
        number("written and read", "LSSA, 256 on", (Int32)(back - was));
        number("put back", "LSSA, as it was", *lssa == was);
    }
    probeEnd();
    return 0;
}
