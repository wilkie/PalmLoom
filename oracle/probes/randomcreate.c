/*
 * SysRandom around DmCreateDatabase: the numbers SysRandom(0) gives first
 * thing, then after a database is made, after it is deleted and made
 * again, and after a second made beside it; and the ticks 30 made and
 * deleted in turn take, and 30 made in a run and then deleted.
 */

#include "probe.h"

static void numbers(const Char *name)
{
    Char text[120], *end = text;
    UInt16 i;

    for (i = 0; i < 4; i++) {
        if (i)
            *end++ = ' ';
        end = probeNumber(end, SysRandom(0));
    }
    probe("random", name, text);
}

static void made(const Char *name, const Char *db)
{
    probeNumber(probeResult, DmCreateDatabase(0, db, 'PLrc', 'DATA', false));
    probe("made", name, probeResult);
    numbers(name);
}

static UInt32 before;

static void start(void)
{
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
}

static void report(const Char *name)
{
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

static void timed(void)
{
    Char name[24];
    Int16 i;

    start();
    for (i = 0; i < 30; i++) {
        DmCreateDatabase(0, "randomcreate t", 'PLrc', 'DATA', false);
        DmDeleteDatabase(0, DmFindDatabase(0, "randomcreate t"));
    }
    report("made and deleted in turn, 30");
    start();
    for (i = 0; i < 30; i++) {
        StrPrintF(name, "randomcreate %d", i);
        DmCreateDatabase(0, name, 'PLrc', 'DATA', false);
    }
    report("made in a run, 30");
    start();
    for (i = 0; i < 30; i++) {
        StrPrintF(name, "randomcreate %d", i);
        DmDeleteDatabase(0, DmFindDatabase(0, name));
    }
    report("found and deleted in a run, 30");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    numbers("first thing");
    made("made", "randomcreate one");
    id = DmFindDatabase(0, "randomcreate one");
    DmDeleteDatabase(0, id);
    made("made again", "randomcreate one");
    made("a second", "randomcreate two");
    DmDeleteDatabase(0, DmFindDatabase(0, "randomcreate one"));
    DmDeleteDatabase(0, DmFindDatabase(0, "randomcreate two"));
    timed();
    numbers("after");
    probeEnd();
    return 0;
}
