/*
 * SysQSort past twelve elements, and SysInsertionSort: elements of a key
 * and a tag, their place before, with ties among the keys, 2 to 300 of
 * them: random keys, all equal, rising, falling, and nearly in order,
 * three pairs exchanged; and of six bytes as well as of four. For each:
 * how many times the comparator is called and a hash of its pairs in
 * order; a hash of the tags after, and, of 90 or fewer, the tags. Then
 * elements none wide, and none and one of them.
 */

#include "probe.h"

static UInt32 seed, hash, calls;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static Int16 byKey(void *one, void *two, Int32 other)
{
    UInt16 *a = one, *b = two;

    calls++;
    hash = hash * 31 + a[1];
    hash = hash * 31 + b[1];
    return other * ((Int16)a[0] - (Int16)b[0]);
}

static void sorted(const Char *name, Boolean quick, UInt16 count, UInt16 pattern, UInt16 width)
{
    static UInt16 elements[900];
    UInt16 i, words = width / 2;
    Char args[30], tags[100], *end;

    seed = count * 7UL + pattern;
    for (i = 0; i < count; i++) {
        UInt16 *it = elements + i * words;

        it[0] = pattern == 0 ? any(count / 2 + 1) : pattern == 1 ? 1 : pattern == 3 ? (count - i) / 2 : i / 3;
        it[1] = i;
        if (words > 2)
            it[2] = ~i;
    }
    for (i = 0; pattern == 4 && i < 3; i++) {
        UInt16 a = any(count) * words, b = any(count) * words, was = elements[a];

        elements[a] = elements[b];
        elements[b] = was;
    }
    calls = hash = 0;
    if (quick)
        SysQSort(elements, count, width, byKey, 1);
    else
        SysInsertionSort(elements, count, width, byKey, 1);
    end = next(args, count);
    end = next(end, pattern);
    next(end, width);
    end = next(probeResult, calls);
    end = next(end, hash);
    hash = 0;
    for (i = 0; i < count; i++) {
        hash = hash * 31 + elements[i * words + 1];
        if (count <= 90)
            tags[i] = (Char)('!' + elements[i * words + 1]);
        if (words > 2 && elements[i * words + 2] != (UInt16)~elements[i * words + 1])
            hash = 0;
    }
    tags[count <= 90 ? count : 0] = 0;
    next(end, hash);
    probe(name, args, probeResult);
    probe("order", args, tags);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 sizes[] = {12, 13, 14, 16, 25, 32, 40, 64, 90, 150, 300};
    UInt16 k, pattern;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (k = 0; k < sizeof(sizes) / sizeof(sizes[0]); k++)
        for (pattern = 0; pattern < 5; pattern++)
            sorted("quick", true, sizes[k], pattern, k & 1 ? 6 : 4);
    for (k = 2; k < 40; k += 9)
        for (pattern = 0; pattern < 5; pattern++)
            sorted("insertion", false, k, pattern, 4);
    calls = hash = 0;
    SysQSort(&calls, 20, 0, byKey, 1);
    SysInsertionSort(&calls, 20, 0, byKey, 1);
    SysQSort(&calls, 1, 4, byKey, 1);
    SysInsertionSort(&calls, 0, 4, byKey, 1);
    probeNumber(probeResult, calls);
    probe("calls", "none wide or none", probeResult);
    probeEnd();
    return 0;
}
