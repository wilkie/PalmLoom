/*
 * Calls new in 3.0 that draw nothing.
 *
 * * StrLocalizeNumber and StrDelocalizeNumber, of a number and with
 *   separators that are each other's.
 * * SysBinarySearch of an array 1 3 3 3 5 7 9, for each number from 0 to
 *   10, the first asked for and not: each element compared, by its place,
 *   what is answered and the position; and of no elements.
 * * SysErrString of errors with a text and without, and with little room,
 *   and SysStringByIndex past its strings and of no list: how long the text
 *   is and its CRC-32, the texts being the ROM's.
 * * SysTaskID is left out: what it answers says nothing.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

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

static Int16 array[9];
static Char calls[120];
static Char *end;

/* The place of each element compared, and other's low digit once. */
static Int16 compare(void const *sought, void const *element, Int32 other)
{
    end = probeNumber(end, (Int16 *)element - array);
    *end++ = other == 7 ? ' ' : '?';
    *end = 0;
    return *(Int16 *)sought - *(Int16 *)element;
}

static void search(Int16 sought, Int16 count, Boolean first)
{
    Char args[30], *p;
    Int32 position = -5;
    Boolean found;

    end = calls;
    *end = 0;
    found = SysBinarySearch(array, count, 2, compare, &sought, 7, &position, first);
    p = probeNumber(args, sought);
    *p++ = ' ';
    p = probeNumber(p, count);
    StrCopy(p, first ? " first" : " any");
    probe("compared", args, calls);
    p = probeNumber(probeResult, found);
    *p++ = ' ';
    probeNumber(p, position);
    probe("SysBinarySearch", args, probeResult);
}

static void numbers(const Char *from, Char thousand, Char decimal)
{
    Char text[30], args[40], *p;

    StrCopy(args, from);
    p = args + StrLen(args);
    *p++ = ' ';
    *p++ = thousand;
    *p++ = decimal;
    *p = 0;
    StrCopy(text, from);
    number("answers its own", args, StrLocalizeNumber(text, thousand, decimal) == text);
    probe("StrLocalizeNumber", args, text);
    StrDelocalizeNumber(text, thousand, decimal);
    probe("and back", args, text);
}

static void text(const Char *function, const Char *args, Char *at, Char *answer)
{
    UInt16 length = StrLen(at);
    UInt32 crc = crc32((UInt8 *)at, length);
    UInt8 hash[4];
    Char *p;

    hash[0] = (UInt8)(crc >> 24);
    hash[1] = (UInt8)(crc >> 16);
    hash[2] = (UInt8)(crc >> 8);
    hash[3] = (UInt8)crc;
    p = probeNumber(probeResult, answer == at);
    *p++ = ' ';
    p = probeNumber(p, length);
    *p++ = ' ';
    probeHex(p, hash, 4);
    probe(function, args, probeResult);
}

static void error(UInt16 err, UInt16 room)
{
    Char at[100], args[30], *p;

    MemSet(at, sizeof at, 'z');
    at[99] = 0;
    p = probeNumber(args, err);
    *p++ = ' ';
    probeNumber(p, room);
    text("SysErrString", args, at, SysErrString(err, at, room));
}

static void byIndex(UInt16 id, UInt16 index, UInt16 room)
{
    Char at[100], args[30], *p;

    MemSet(at, sizeof at, 'z');
    at[99] = 0;
    p = probeNumber(args, id);
    *p++ = ' ';
    p = probeNumber(p, index);
    *p++ = ' ';
    probeNumber(p, room);
    text("SysStringByIndex", args, at, SysStringByIndex(id, index, at, room));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Int16 values[7] = { 1, 3, 3, 3, 5, 7, 9 };
    Int16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    numbers("1,234,567.89", '.', ',');
    numbers("1,234,567.89", ' ', ',');
    numbers("1,234,567.89", '\'', '.');
    numbers("-12", '.', ',');
    numbers("", '.', ',');
    for (i = 0; i < 7; i++)
        array[i] = values[i];
    array[7] = 9;
    array[8] = 9;
    for (i = 0; i <= 10; i++) {
        search(i, 7, false);
        search(i, 7, true);
    }
    search(1, 1, false);
    search(0, 1, false);
    search(2, 1, false);
    search(5, 6, true);
    search(1, 0, true);
    error(0x0102, 90);
    error(0x0103, 90);
    error(0x0203, 90);
    error(0x01FF, 90);
    error(0x0302, 90);
    error(0x1101, 90);
    error(0x1502, 90);
    error(0x7F01, 90);
    error(0, 90);
    error(0x0102, 10);
    error(0x0102, 1);
    error(0x0102, 0);
    error(0x7F01, 7);
    error(0x7F01, 8);
    byIndex(10001, 2, 90);
    byIndex(10001, 250, 90);
    byIndex(9, 0, 90);
    byIndex(10001, 2, 5);
    probeEnd();
    return 0;
}
