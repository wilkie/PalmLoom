/*
 * What FrmGotoForm, which answers nothing, leaves in D0: set to a value
 * of the probe's first, the call made by its trap, and read straight
 * after. Some programs of the day take D0 as an answer. A0 is left
 * pointing into the system's memory, which is not recorded.
 */

#include "probe.h"

static void left(const Char *name, UInt16 form, UInt32 before)
{
    UInt32 d0, a0;
    Char text[40];

    asm volatile("move.l %2,%%d0\n\t"
                 "move.l %2,%%a0\n\t"
                 "move.w %3,-(%%sp)\n\t"
                 "trap #15\n\t"
                 "dc.w 0xA19B\n\t"
                 "addq.l #2,%%sp\n\t"
                 "move.l %%d0,%0\n\t"
                 "move.l %%a0,%1"
                 : "=d"(d0), "=a"(a0)
                 : "g"(before), "g"(form)
                 : "d0", "d1", "d2", "a0", "a1", "memory", "cc");
    probeHex(text, (UInt8 *)&d0, 4);
    (void)a0;
    probe("left", name, text);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    left("form 1000, 12345678", 1000, 0x12345678L);
    left("form 1000, FFFFFFFF", 1000, 0xFFFFFFFFL);
    left("form 2000, 0", 2000, 0);
    probeEnd();
    return 0;
}
