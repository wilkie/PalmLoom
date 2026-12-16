/*
 * DmResetRecordStates: a database of the probe's own of three records,
 * one got (busy), one made secret and dirty, one as it was; each record's
 * attributes before and after, and what it answers.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void attributes(DmOpenRef db, const Char *when)
{
    UInt16 i;
    Char args[32];

    for (i = 0; i < 3; i++) {
        UInt16 attr = 0;

        DmRecordInfo(db, i, &attr, 0, 0);
        StrCopy(args, when);
        StrCat(args, " ");
        probeNumber(args + StrLen(args), i);
        number("attributes", args, attr);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef db;
    LocalID id;
    UInt16 i, at, attr;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    DmCreateDatabase(0, "PLresetstates", 'PLpb', 'DATA', false);
    id = DmFindDatabase(0, "PLresetstates");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 0; i < 3; i++) {
        at = i;
        DmNewRecord(db, &at, 4);
        DmReleaseRecord(db, at, false);
    }
    DmGetRecord(db, 0);
    DmRecordInfo(db, 1, &attr, 0, 0);
    attr |= dmRecAttrSecret | dmRecAttrDirty;
    DmSetRecordInfo(db, 1, &attr, 0);
    attributes(db, "before");
    number("answered", "", DmResetRecordStates(db));
    attributes(db, "after");
    number("released", "0", DmReleaseRecord(db, 0, false));
    attributes(db, "released");

    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    probeEnd();
    return 0;
}
