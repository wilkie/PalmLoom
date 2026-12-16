/*
 * As trapcost, of a form drawn and the database calls programs make
 * most: FrmDrawForm of a form of a title and two buttons, and of one of a
 * title alone; DmNumRecords; DmQueryRecord; DmWrite of 16 and 160 bytes
 * into a record; DmGetRecord with DmReleaseRecord; DmGetResource of the
 * system's with DmReleaseResource. The forms are left as they are when
 * the probe ends.
 */

#include "probe.h"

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

static void drawn(UInt16 id, const Char *name)
{
    FormType *form = FrmInitForm(id);
    Int32 i;

    FrmSetActiveForm(form);
    start();
    for (i = 0; i < 200; i++)
        FrmDrawForm(form);
    report(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int32 i;
    DmOpenRef db;
    LocalID id;
    UInt16 at = 0;
    MemHandle h;
    void *p;
    Char bytes[160];
    volatile UInt32 sink = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    drawn(1000, "FrmDrawForm of a title and two buttons, 200");
    drawn(1100, "FrmDrawForm of a title alone, 200");

    DmCreateDatabase(0, "PLtrapcost5", 'PLpb', 'DATA', false);
    id = DmFindDatabase(0, "PLtrapcost5");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    h = DmNewRecord(db, &at, 200);
    DmReleaseRecord(db, at, true);
    MemSet(bytes, sizeof(bytes), 0x5A);

    start();
    for (i = 0; i < 20000L; i++)
        sink += DmNumRecords(db);
    report("DmNumRecords, 20,000");

    start();
    for (i = 0; i < 20000L; i++)
        sink += (UInt32)DmQueryRecord(db, 0);
    report("DmQueryRecord, 20,000");

    h = DmGetRecord(db, 0);
    p = MemHandleLock(h);
    start();
    for (i = 0; i < 2000L; i++)
        DmWrite(p, 0, bytes, 16);
    report("DmWrite of 16, 2,000");
    start();
    for (i = 0; i < 2000L; i++)
        DmWrite(p, 0, bytes, 160);
    report("DmWrite of 160, 2,000");
    MemHandleUnlock(h);
    DmReleaseRecord(db, 0, true);

    start();
    for (i = 0; i < 2000L; i++) {
        DmGetRecord(db, 0);
        DmReleaseRecord(db, 0, false);
    }
    report("DmGetRecord and DmReleaseRecord, 2,000");

    start();
    for (i = 0; i < 2000L; i++)
        DmReleaseResource(DmGetResource('tSTR', 10000));
    report("DmGetResource of the system's and DmReleaseResource, 2,000");

    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    probeEnd();
    return 0;
}
