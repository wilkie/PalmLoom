/*
 * SysQSort where elements are equal, as the Launcher's are when it sorts
 * its programs by category: two-byte elements, a key and a tag, compared
 * by key only. For each array: the tags' order after, and every pair the
 * comparator was given, by tag. All keys equal at sizes 2 to 12; then
 * keys of a few patterns with ties among others.
 */

#include "probe.h"

static Char calls[600];
static UInt16 called;

static Int16 byKey(void *a, void *b, Int32 other)
{
    UInt8 *x = (UInt8 *)a, *y = (UInt8 *)b;

    if (called + 3 < sizeof calls) {
        calls[called++] = 'a' + x[1];
        calls[called++] = 'a' + y[1];
        calls[called++] = ' ';
        calls[called] = 0;
    }
    return (Int16)x[0] - (Int16)y[0];
}

static void sorted(const Char *name, const UInt8 *keys, UInt16 n)
{
    UInt8 a[32];
    Char order[20];
    UInt16 i;

    for (i = 0; i < n; i++) {
        a[2 * i] = keys[i];
        a[2 * i + 1] = i;
    }
    called = 0;
    calls[0] = 0;
    SysQSort(a, n, 2, byKey, 0);
    for (i = 0; i < n; i++)
        order[i] = 'a' + a[2 * i + 1];
    order[n] = 0;
    probe("order", name, order);
    probe("calls", name, calls);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt8 same[12] = {0};
    static const UInt8 mixed1[8] = {3, 1, 3, 2, 1, 3, 2, 1};
    static const UInt8 mixed2[10] = {5, 5, 1, 5, 2, 2, 9, 5, 1, 0};
    static const UInt8 mixed3[7] = {1, 2, 3, 1, 2, 3, 1};
    static const UInt8 mixed4[11] = {2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0};
    static const Char *names[] = {"", "", "2 same", "3 same", "4 same",
        "5 same", "6 same", "7 same", "8 same", "9 same", "10 same",
        "11 same", "12 same"};
    UInt16 n;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (n = 2; n <= 12; n++)
        sorted(names[n], same, n);
    sorted("mixed 1", mixed1, 8);
    sorted("mixed 2", mixed2, 10);
    sorted("mixed 3", mixed3, 7);
    sorted("mixed 4", mixed4, 11);
    probeEnd();
    return 0;
}
