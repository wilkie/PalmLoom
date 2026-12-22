/*
 * The SysAppInfoType SysAppStartup gives a program, as Space Trader's
 * start-up code reads it to load its code: found on the stack, where the
 * start-up code keeps it, by the command, parameter block and flags
 * PilotMain is given; each field of it, as it is, or how it stands to
 * what the program can find of itself: code 1's handle, its stack, its
 * globals. Nothing in it followed.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void hex(const Char *args, UInt32 value)
{
    StrPrintF(probeResult, "%lx", value);
    probe("field", args, probeResult);
}

static UInt8 *findInfo(UInt16 cmd, MemPtr block, UInt16 flags, UInt8 *from)
{
    UInt8 *at;

    from = (UInt8 *)(((UInt32)from + 1) & ~1UL);
    for (at = from; at < from + 512; at += 2) {
        UInt8 *p = *(UInt8 **)at;

        /* In RAM, or in the card's addresses of it. */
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
    UInt8 *info;
    UInt32 a5;
    MemHandle code;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    asm volatile("move.l %%a5, %0" : "=g"(a5));
    info = findInfo(cmd, cmdPBP, launchFlags, &local);
    number("found", "info", info != 0);
    if (info) {
        code = DmGet1Resource('code', 1);
        number("codeH", "is DmGet1Resource of code 1", *(MemHandle *)(info + 12) == code);
        DmReleaseResource(code);
        hex("codeH", *(UInt32 *)(info + 12));
        hex("dbP", *(UInt32 *)(info + 16));
        number("stackP", "below a local by", (Int32)((UInt32)&local - *(UInt32 *)(info + 20)));
        number("globalsChunkP", "below A5 by", (Int32)(a5 - *(UInt32 *)(info + 24)));
        number("a5Ptr", "is A5", *(UInt32 *)(info + 40) == a5);
        number("stackEndP", "above a local by", (Int32)(*(UInt32 *)(info + 44) - (UInt32)&local));
        number("globalEndP", "above A5 by", (Int32)(*(UInt32 *)(info + 48) - a5));
        number("rootP", "is the info", *(UInt32 *)(info + 52) == (UInt32)info);
        hex("taskID", *(UInt32 *)(info + 8));
        hex("memOwnerID", *(UInt16 *)(info + 28));
        hex("dmAccessP", *(UInt32 *)(info + 30));
        hex("dmLastErr", *(UInt16 *)(info + 34));
        hex("errExceptionP", *(UInt32 *)(info + 36));
        hex("extraP", *(UInt32 *)(info + 56));
        hex("launchFlags", *(UInt16 *)(info + 6));
    }
    probeEnd();
    return 0;
}
