/*
 * A database opened while it is open: each of eight modes asked of one not
 * open, and while it is open to read, to write, exclusively, and twice;
 * after the one that wrote is closed, the other left; by its type and
 * creator; of one marked not to be written, closed and open; of the ROM's
 * own databases, the System the system keeps open and one it does not; of
 * the probe's own; and of Graffiti's shortcuts. Whether it opens, and what
 * DmGetLastErr then says.
 */

#include "alerts.h"

static LocalID id;
static UInt16 card;

static const UInt16 modes[] = { 1, 2, 3, 5, 7, 9, 11, 17 };

static void answer(const Char *function, const Char *args, UInt16 mode, DmOpenRef db)
{
    Err error = DmGetLastErr();
    Char *p = probeResult;

    StrCopy(probeArgs, args);
    StrCat(probeArgs, " ");
    probeNumber(probeArgs + StrLen(probeArgs), mode);
    p = probeNumber(p, db != 0);
    *p++ = ' ';
    probeNumber(p, error);
    probe(function, probeArgs, probeResult);
}

/* Each mode asked for, and closed again where it was given. */
static void each(const Char *args)
{
    UInt16 i;
    DmOpenRef db;

    for (i = 0; i < sizeof modes / sizeof modes[0]; i++) {
        db = DmOpenDatabase(card, id, modes[i]);
        answer("DmOpenDatabase", args, modes[i], db);
        if (db)
            DmCloseDatabase(db);
    }
}

static void held(const Char *args, UInt16 mode)
{
    DmOpenRef db = DmOpenDatabase(card, id, mode);

    answer("held", args, mode, db);
    each(args);
    if (db)
        DmCloseDatabase(db);
}

static void named(const Char *name)
{
    id = DmFindDatabase(0, (Char *)name);
    card = 0;
    probeNumber(probeResult, id != 0);
    probe("DmFindDatabase", name, probeResult);
    if (!id)
        return;
    each(name);
    held(name, dmModeReadOnly);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef one, two;
    UInt16 attributes;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    alertsOpen();
    DmCreateDatabase(0, "Opened", 'PLop', 'DATA', false);
    id = DmFindDatabase(0, "Opened");
    each("closed");
    held("open to read", dmModeReadOnly);
    held("open to write", dmModeReadWrite);
    held("open to write alone", dmModeWrite);
    held("open exclusively", dmModeReadOnly | dmModeExclusive);
    held("open exclusively to write", dmModeReadWrite | dmModeExclusive);
    held("left open", dmModeReadOnly | dmModeLeaveOpen);

    one = DmOpenDatabase(0, id, dmModeReadWrite);
    two = DmOpenDatabase(0, id, dmModeReadOnly);
    answer("DmOpenDatabase", "the second", 1, two);
    each("open twice");
    DmCloseDatabase(one);
    each("the writer closed");
    one = DmOpenDatabase(0, id, dmModeReadWrite);
    answer("DmOpenDatabase", "a writer again", 3, one);
    DmCloseDatabase(two);
    each("the reader closed");
    for (i = 0; i < sizeof modes / sizeof modes[0]; i++) {
        two = DmOpenDatabaseByTypeCreator('DATA', 'PLop', modes[i]);
        answer("DmOpenDatabaseByTypeCreator", "open to write", modes[i], two);
        if (two)
            DmCloseDatabase(two);
    }
    DmCloseDatabase(one);

    attributes = dmHdrAttrReadOnly;
    DmSetDatabaseInfo(0, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    each("not to be written");
    held("not to be written, open", dmModeReadOnly);
    attributes = 0;
    DmSetDatabaseInfo(0, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    DmDeleteDatabase(0, id);

    named("System");
    named("Memo Pad");
    named("Graffiti ShortCuts");
    SysCurAppDatabase(&card, &id);
    each("the probe's own");
    held("the probe's own", dmModeReadOnly);
    alertsClose();
    probeEnd();
    return 0;
}
