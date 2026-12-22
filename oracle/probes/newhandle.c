/*
 * DmNewHandle, as Puzzle calls it, of 100, 6,400, 64,000 and 2,000,000
 * bytes in a database of the probe's: its handle in A0 nought or not, D0
 * the same as A0 or not, and DmGetLastErr after; each freed again.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void newHandle(DmOpenRef db, UInt32 size, const Char *name)
{
    UInt32 d0, a0;

    asm volatile("move.l %3,-(%%sp)\n\t"
                 "move.l %2,-(%%sp)\n\t"
                 "trap #15\n\t"
                 "dc.w 0xA059\n\t"
                 "addq.l #8,%%sp\n\t"
                 "move.l %%d0,%0\n\t"
                 "move.l %%a0,%1"
                 : "=d"(d0), "=a"(a0)
                 : "g"(db), "g"(size)
                 : "d0", "d1", "d2", "a0", "a1", "memory", "cc");
    number("made", name, a0 != 0);
    number("D0 is A0", name, d0 == a0);
    number("D0 nought", name, d0 == 0);
    number("DmGetLastErr", name, DmGetLastErr());
    if (a0)
        MemHandleFree((MemHandle)a0);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef db;
    LocalID id;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    DmCreateDatabase(0, "PLnewhandle", 'PLpb', 'DATA', false);
    id = DmFindDatabase(0, "PLnewhandle");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    newHandle(db, 100, "100");
    newHandle(db, 6400, "6,400");
    newHandle(db, 64000, "64,000");
    newHandle(db, 2000000, "2,000,000");
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);

    probeEnd();
    return 0;
}
