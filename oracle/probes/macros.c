/*
 * The Graffiti shortcuts after the reset: GrfGetMacroName of each index
 * from 0 until it refuses, the name by size and CRC; GrfGetMacro of each
 * name, its error, and its expansion by size and CRC, as the ROM's
 * content is recorded. The System's default image (dflt 10000, its macr
 * 10000) has fifteen; the reset adds three after them.
 */

#include "probe.h"

/* CRC-32, as picture.h has it. */
static UInt32 crc32(const UInt8 *bytes, UInt16 length)
{
    UInt32 crc = 0xFFFFFFFFUL;
    UInt16 i;
    Int16 bit;

    for (i = 0; i < length; i++) {
        crc ^= bytes[i];
        for (bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ (0xEDB88320UL & (0 - (crc & 1)));
    }
    return ~crc;
}

static void hashed(const Char *function, const Char *args, const UInt8 *bytes, UInt16 size)
{
    Char *p = probeNumber(probeResult, (Int32)size);

    *p++ = ' ';
    probeNumber(p, size ? (Int32)crc32(bytes, size) : 0);
    probe(function, args, probeResult);
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 index;
    Char which[8];
    Char name[32];
    UInt8 data[256];
    UInt16 length;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (index = 0; index < 40; index++) {
        probeNumber(which, index);
        MemSet(name, sizeof(name), 0);
        err = GrfGetMacroName(index, name);
        number("name error", which, err);
        if (err)
            break;
        hashed("name", which, (const UInt8 *)name, StrLen(name));
        length = sizeof(data);
        err = GrfGetMacro(name, data, &length);
        number("macro error", which, err);
        hashed("macro", which, data, err ? 0 : length);
    }
    probeEnd();
    return 0;
}
