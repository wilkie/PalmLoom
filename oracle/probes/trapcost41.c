/*
 * As trapcost, of the sorts: SysQSort and SysInsertionSort of elements in
 * order, turned about and mixed, few and many, narrow and wide, by a
 * comparator that does next to nothing; how often it is asked, and the
 * ticks of several sorts, the filling's taken off.
 */

#include "probe.h"

static UInt32 before, asked;

static Int16 compare(void *one, void *two, Int32 other)
{
    asked++;
    return (Int16)(*(UInt16 *)one - *(UInt16 *)two);
}

static void fill(UInt8 *base, UInt16 count, UInt16 width, UInt16 how)
{
    UInt16 i, n = 7;

    for (i = 0; i < count; i++) {
        n = (UInt16)(n * 73 + 41) & 1023;
        *(UInt16 *)(base + i * width) = how == 0 ? i : how == 1 ? count - i : n;
    }
}

static void sort(const Char *name, Boolean quick, UInt16 count, UInt16 width, UInt16 how, UInt16 times)
{
    MemPtr base = MemPtrNew((UInt32)count * width);
    UInt32 spent = 0;
    UInt16 i;
    Char *p;

    asked = 0;
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
    for (i = 0; i < times; i++)
        fill(base, count, width, how);
    spent = TimGetTicks() - before;
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
    for (i = 0; i < times; i++) {
        fill(base, count, width, how);
        if (quick)
            SysQSort(base, count, width, (CmpFuncPtr)compare, 0);
        else
            SysInsertionSort(base, count, width, (CmpFuncPtr)compare, 0);
    }
    spent = TimGetTicks() - before - spent;
    p = probeNumber(probeResult, (Int32)asked);
    StrCopy(p, " in ");
    probeNumber(p + 4, (Int32)spent);
    probe("asked and ticks", name, probeResult);
    MemPtrFree(base);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    sort("insertion, 5 in order, 2 wide, 200 times", false, 5, 2, 0, 200);
    sort("insertion, 100 in order, 2 wide, 60 times", false, 100, 2, 0, 60);
    sort("insertion, 100 turned about, 2 wide, 30 times", false, 100, 2, 1, 30);
    sort("insertion, 100 mixed, 2 wide, 30 times", false, 100, 2, 2, 30);
    sort("insertion, 100 mixed, 32 wide, 12 times", false, 100, 32, 2, 12);
    sort("insertion, 200 mixed, 2 wide, 12 times", false, 200, 2, 2, 12);
    sort("quick, 5 mixed, 2 wide, 200 times", true, 5, 2, 2, 200);
    sort("quick, 100 in order, 2 wide, 40 times", true, 100, 2, 0, 40);
    sort("quick, 100 mixed, 2 wide, 15 times", true, 100, 2, 2, 15);
    sort("quick, 100 mixed, 32 wide, 8 times", true, 100, 32, 2, 8);
    sort("quick, 400 mixed, 2 wide, 3 times", true, 400, 2, 2, 3);
    sort("quick, 400 mixed, 8 wide, 10 times", true, 400, 8, 2, 10);
    sort("quick, 400 turned about, 8 wide, 10 times", true, 400, 8, 1, 10);
    probeEnd();
    return 0;
}
