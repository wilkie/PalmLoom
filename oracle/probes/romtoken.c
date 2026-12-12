/*
 * SysGetROMToken, HwrGetROMToken's public name, of card 0: for each of
 * several tokens -- the serial number's 'snum', and others of
 * <Hardware.h> -- its error, its size, its data pointer left as it was
 * or written, nought or not, and where it is given its bytes up to 16 in
 * hex. Then of card 1.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void token(UInt16 card, UInt32 which, const Char *name)
{
    UInt8 *data = (UInt8 *)0x1234;
    UInt16 size = 0xBEEF, i;
    Err err = SysGetROMToken(card, which, &data, &size);
    Char args[16];

    StrCopy(args, name);
    if (card) StrCat(args, " card 1");
    number("error", args, err);
    number("size", args, size);
    probe("data", args, data == (UInt8 *)0x1234 ? "untouched" : data ? "given" : "nought");
    if (!err && data) {
        Char *q = probeResult;

        for (i = 0; i < size && i < 16; i++) {
            *q++ = "0123456789ABCDEF"[data[i] >> 4];
            *q++ = "0123456789ABCDEF"[data[i] & 15];
        }
        *q = 0;
        probe("bytes", args, probeResult);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    token(0, 'snum', "snum");
    token(0, 'irda', "irda");
    token(0, 'flex', "flex");
    token(0, 'cd01', "cd01");
    token(0, 'cd02', "cd02");
    token(0, 'cd03', "cd03");
    token(0, 'hwid', "hwid");
    token(0, 'ABCD', "ABCD");
    token(1, 'snum', "snum");
    probeEnd();
    return 0;
}
