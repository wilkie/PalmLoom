/*
 * Two traps of the table's later numbers that games call, as the 3.0
 * ROM answers them: 0xA304, which is WinSetColors in Palm OS 3.5, as
 * ChessGenius and Backgammon call it, given four buffers of 0xAA, which
 * of them it writes, then given colors of its
 * own and asked again, and given nils; and 0xA33C, SysGetAppInfo,
 * as Vexed calls it: whether what it answers and writes is the info
 * SysAppStartup gave the program, found on the stack as appinfo finds
 * it, its command and its owner's ID.
 */

#include "probe.h"

void TrapA304(void *a, void *b, void *c, void *d) SYS_TRAP(0xA304);
void *TrapA33C(void **ui, void **action) SYS_TRAP(0xA33C);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static UInt8 *findInfo(UInt16 cmd, MemPtr block, UInt16 flags, UInt8 *from)
{
    UInt8 *at;

    from = (UInt8 *)(((UInt32)from + 1) & ~1UL);
    for (at = from; at < from + 512; at += 2) {
        UInt8 *p = *(UInt8 **)at;

        if (((UInt32)p & 1) || (UInt32)p < 0x100
            || ((UInt32)p >= 0x00200000 && ((UInt32)p < 0x10000000 || (UInt32)p >= 0x10200000)))
            continue;
        if (*(UInt16 *)p == cmd && *(MemPtr *)(p + 2) == block && *(UInt16 *)(p + 6) == flags)
            return p;
    }
    return 0;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt8 local;
    UInt8 buffers[4][8];
    void *ui = (void *)0xAAAAAAAA, *action = (void *)0xAAAAAAAA, *answer;
    UInt8 *info;
    Int16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    MemSet(buffers, sizeof(buffers), 0xAA);
    TrapA304(buffers[0], buffers[1], buffers[2], buffers[3]);
    for (i = 0; i < 4; i++) {
        Char name[12];

        StrPrintF(name, "buffer %d", i);
        probeHex(probeResult, buffers[i], 8);
        probe("A304", name, probeResult);
    }

    MemSet(buffers, sizeof(buffers), 0xAA);
    buffers[0][0] = 0; buffers[0][1] = 0x11; buffers[0][2] = 0x22; buffers[0][3] = 0x33;
    buffers[2][0] = 0; buffers[2][1] = 0x44; buffers[2][2] = 0x55; buffers[2][3] = 0x66;
    TrapA304(buffers[0], buffers[1], buffers[2], buffers[3]);
    probeHex(probeResult, buffers[1], 8);
    probe("A304 given colors", "buffer 1", probeResult);
    probeHex(probeResult, buffers[3], 8);
    probe("A304 given colors", "buffer 3", probeResult);
    MemSet(buffers, sizeof(buffers), 0xAA);
    TrapA304(0, buffers[1], 0, buffers[3]);
    probeHex(probeResult, buffers[1], 8);
    probe("A304 after", "buffer 1", probeResult);
    probeHex(probeResult, buffers[3], 8);
    probe("A304 after", "buffer 3", probeResult);
    TrapA304(0, 0, 0, 0);
    number("A304", "all nil", 1);

    info = findInfo(cmd, cmdPBP, launchFlags, &local);
    answer = TrapA33C(&ui, &action);
    number("A33C", "answer is the info", answer == (void *)info);
    number("A33C", "ui is the info", ui == (void *)info);
    number("A33C", "action is the info", action == (void *)info);
    number("A33C", "ui is the answer", ui == answer);
    StrPrintF(probeResult, "%lx", (UInt32)action);
    probe("A33C", "action", probeResult);
    if (answer) {
        number("A33C", "answer's command", *(UInt16 *)answer);
        number("A33C", "answer's owner", *(UInt16 *)((UInt8 *)answer + 28));
    }
    probeEnd();
    return 0;
}
