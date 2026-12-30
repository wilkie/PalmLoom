/*
 * The pointer to a program's SysAppInfoType, which the system keeps in the
 * long A5 points at, in the program's own globals: every look at the
 * resources and databases open goes by it. Whether it is what trap 0xA33C
 * (SysGetAppInfo of later Palm OS) answers and writes; and with the long
 * made to point at a copy, what the trap answers then, and whether
 * DmGetResource still finds the program's code and the system's alert.
 * Rot13 Code writes over it, and the next resource stops the device
 * (corpus/rot13ckeys).
 */

#include "probe.h"

extern void *appInfo(void **ui, void **action) SYS_TRAP(0xA33C);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void look(const Char *name, void **at)
{
    void *ui = 0, *action = 0, *is;
    MemHandle h;

    is = appInfo(&ui, &action);
    number("answered is the long at A5", name, is == *at);
    number("ui is the long at A5", name, ui == *at);
    number("action", name, (Int32)action);
    h = DmGetResource('code', 1);
    number("code 1 found", name, h != 0);
    if (h)
        DmReleaseResource(h);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    void **at;
    void *own;
    UInt8 *copy;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    asm volatile("move.l %%a5, %0" : "=g"(at));
    own = *at;
    number("command", "", *(UInt16 *)own);
    look("own", at);
    copy = MemPtrNew(64);
    MemMove(copy, own, 64);
    *at = copy;
    look("copy", at);
    *at = own;
    MemPtrFree(copy);
    probeEnd();
    return 0;
}
