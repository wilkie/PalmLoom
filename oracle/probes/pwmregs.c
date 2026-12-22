/*
 * The DragonBall's PWM, its sound, as Think drives it, and the UART's
 * control register: PWMC, PWMP, PWMW and PWMCNT, as the MC68328's manual
 * places them, and USTCNT, read as Palm OS 3.0 leaves them; then the
 * period and width written and read back, the PWM enabled and read, its
 * counter read twice, and the PWM disabled again, as Think does it.
 * USTCNT is not written: the probe's records go through the UART.
 */

#include "probe.h"

#define REG16(a) (*(volatile UInt16 *)(a))
#define PWMC REG16(0xFFFFF500L)
#define PWMP REG16(0xFFFFF502L)
#define PWMW REG16(0xFFFFF504L)
#define PWMCNT REG16(0xFFFFF506L)
#define USTCNT REG16(0xFFFFF900L)

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 a, b;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    number("register", "PWMC", PWMC);
    number("register", "PWMP", PWMP);
    number("register", "PWMW", PWMW);
    number("register", "PWMCNT", PWMCNT);
    number("register", "USTCNT", USTCNT);

    PWMC = 0;
    number("written and read", "PWMC 0", PWMC);
    PWMP = 0x1234;
    number("written and read", "PWMP 0x1234", PWMP);
    PWMW = 0x0567;
    number("written and read", "PWMW 0x0567", PWMW);
    PWMC = 0x10;
    number("written and read", "PWMC 0x10", PWMC);
    a = PWMCNT;
    b = PWMCNT;
    number("counter", "first", a);
    number("counter", "second", b);
    number("read again", "PWMC", PWMC);
    PWMC = 0;
    number("written and read", "PWMC 0 again", PWMC);
    number("read again", "PWMP", PWMP);
    number("read again", "PWMW", PWMW);

    probeEnd();
    return 0;
}
