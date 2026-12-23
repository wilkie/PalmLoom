/*
 * ErrSetJump, ErrLongJump and ErrThrow, as P_Note, ScratchPad and the
 * ToDo programs' ErrTry use them:
 *
 * * ErrSetJump's buffer: D3 to D7 and A2 to A4 set to known values first,
 *   each of its twelve longs named by what it equals: one of those, the
 *   address after the trap, A5, A6, or the stack pointer before the
 *   buffer's pointer was pushed or after; and what it answers.
 * * ErrTry with ErrThrow of 1234 inside: the error ErrCatch has, that the
 *   code after the throw did not run, that a local changed before the
 *   throw is kept, and the exception list empty again after; ErrTry with
 *   no throw, its body run once and the list empty after.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static const Char *named(UInt32 v, UInt32 pc, UInt32 a5, UInt32 a6, UInt32 sp)
{
    static Char other[12];

    if (v == 0x33333333) return "D3";
    if (v == 0x44444444) return "D4";
    if (v == 0x55555555) return "D5";
    if (v == 0x66666666) return "D6";
    if (v == 0x77777777) return "D7";
    if (v == 0x0000A2A2) return "A2";
    if (v == 0x0000A3A3) return "A3";
    if (v == 0x0000A4A4) return "A4";
    if (v == pc) return "after the trap";
    if (v == a5) return "A5";
    if (v == a6) return "A6";
    if (v == sp) return "SP";
    if (v == sp - 4) return "SP less 4";
    StrPrintF(other, "%lx", v);
    return other;
}

static UInt32 buf[12];

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 sp, pc, a5, a6;
    UInt16 answer;
    Int16 i;
    volatile Int16 reached = 0, kept = 0, ran = 0;
    Err caught = 0;
    Char args[16];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    asm volatile(
        "move.l #0x33333333,%%d3\n\t"
        "move.l #0x44444444,%%d4\n\t"
        "move.l #0x55555555,%%d5\n\t"
        "move.l #0x66666666,%%d6\n\t"
        "move.l #0x77777777,%%d7\n\t"
        "move.l #0xA2A2,%%a2\n\t"
        "move.l #0xA3A3,%%a3\n\t"
        "move.l #0xA4A4,%%a4\n\t"
        "move.l %%a5,%2\n\t"
        "move.l %%a6,%3\n\t"
        "move.l %%sp,%0\n\t"
        "move.l %5,-(%%sp)\n\t"
        "trap #15\n\t"
        ".word 0xA085\n"
        "1:\taddq.l #4,%%sp\n\t"
        "move.w %%d0,%4\n\t"
        "lea 1b(%%pc),%%a0\n\t"
        "move.l %%a0,%1\n\t"
        : "=m"(sp), "=m"(pc), "=m"(a5), "=m"(a6), "=m"(answer)
        : "g"(buf)
        : "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "a0", "a1", "a2", "a3", "a4", "memory");
    number("ErrSetJump", "answer", answer);
    for (i = 0; i < 12; i++) {
        StrPrintF(args, "long %d", i);
        probe("ErrSetJump buffer", args, named(buf[i], pc, a5, a6, sp));
    }

    ErrTry {
        kept = 5;
        ErrThrow(1234);
        reached = 1;
    } ErrCatch(err) {
        caught = err;
    } ErrEndCatch
    number("ErrThrow", "caught", caught);
    number("ErrThrow", "after the throw reached", reached);
    number("ErrThrow", "local kept", kept);
    number("ErrThrow", "list empty after", *ErrExceptionList() == 0);

    ErrTry {
        ran++;
    } ErrCatch(err) {
        ran += 100 + (err & 0);
    } ErrEndCatch
    number("ErrTry", "ran", ran);
    number("ErrTry", "list empty after", *ErrExceptionList() == 0);
    probeEnd();
    return 0;
}
