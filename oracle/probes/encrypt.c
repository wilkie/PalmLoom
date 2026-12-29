/*
 * EncDigestMD4 and EncDigestMD5 of 0 to 1,000 bytes, those about where the
 * padding takes another block among them; and EncDES of blocks by keys,
 * their parity right and wrong, each way, and in place. The errors, the
 * bytes, and that the bytes given are left.
 */

#include "probe.h"

Err EncDES(UInt8 *srcP, UInt8 *keyP, UInt8 *dstP, Boolean encrypt) SYS_TRAP(sysTrapEncDES);
Err EncDigestMD4(UInt8 *strP, UInt16 strLen, UInt8 digestP[16]) SYS_TRAP(sysTrapEncDigestMD4);
Err EncDigestMD5(UInt8 *strP, UInt16 strLen, UInt8 digestP[16]) SYS_TRAP(sysTrapEncDigestMD5);

static void report(const Char *what, UInt16 n, Err err, const UInt8 *bytes, UInt16 count)
{
    Char args[12], *p;

    probeNumber(args, n);
    p = probeNumber(probeResult, err);
    *p++ = ' ';
    probeHex(p, bytes, count);
    probe(what, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 lengths[] = {0, 1, 3, 55, 56, 57, 63, 64, 65, 119, 120, 128, 1000};
    static const UInt8 keys[5][8] = {
        {0, 0, 0, 0, 0, 0, 0, 0},
        {0x13, 0x34, 0x57, 0x79, 0x9B, 0xBC, 0xDF, 0xF1},
        {0x12, 0x35, 0x56, 0x78, 0x9A, 0xBD, 0xDE, 0xF0},
        {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
        {'P', 'a', 'l', 'm', 'L', 'o', 'o', 'm'}};
    static UInt8 text[1000];
    UInt8 out[16], block[8];
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (i = 0; i < 1000; i++)
        text[i] = (UInt8)(i * 7 + 3);
    for (i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
        MemSet(out, 16, 0);
        report("MD4", lengths[i], EncDigestMD4(text, lengths[i], out), out, 16);
        MemSet(out, 16, 0);
        report("MD5", lengths[i], EncDigestMD5(text, lengths[i], out), out, 16);
    }
    report("text", 16, 0, text, 16);
    for (i = 0; i < 5; i++) {
        Err err;

        err = EncDES(text + 8 * i, (UInt8 *)keys[i], out, true);
        report("encrypted", i, err, out, 8);
        err = EncDES(out, (UInt8 *)keys[i], block, false);
        report("decrypted", i, err, block, 8);
        err = EncDES(block, (UInt8 *)keys[i], block, 2);
        report("in place", i, err, block, 8);
        err = EncDES(text + 8 * i, (UInt8 *)keys[i], out, false);
        report("the other way", i, err, out, 8);
    }
    probeEnd();
    return 0;
}
