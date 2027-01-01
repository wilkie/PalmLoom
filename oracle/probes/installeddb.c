/*
 * What the calls that install a database leave of it: its header, its
 * records, and the unique ID the next record made in it is given; and the
 * program's own, installed a resource at a time.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, UInt32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void header(const Char *args, LocalID id)
{
    Char name[dmDBNameLength];
    UInt16 attributes = 0, version = 0;
    UInt32 made = 0, changed = 0, kept = 0, modification = 0, type = 0, creator = 0;
    UInt32 records = 0, total = 0, data = 0;
    LocalID appInfo = 1, sortInfo = 1;

    number("DmDatabaseInfo", args,
           DmDatabaseInfo(0, id, name, &attributes, &version, &made, &changed, &kept,
                          &modification, &appInfo, &sortInfo, &type, &creator));
    probe("name", args, name);
    number("attributes", args, attributes);
    number("version", args, version);
    number("modification number", args, modification);
    number("made in the last minute", args, TimGetSeconds() - made < 60);
    number("changed in the last minute", args, TimGetSeconds() - changed < 60);
    number("backed up", args, kept);
    number("app info", args, appInfo != 0);
    number("sort info", args, sortInfo != 0);
    DmDatabaseSize(0, id, &records, &total, &data);
    number("records", args, records);
    number("total bytes", args, total);
    number("data bytes", args, data);
}

/* The ID whole, or of one made here its low twelve bits. */
static void record(const Char *args, DmOpenRef db, UInt16 at, Boolean which)
{
    UInt16 attributes = 0;
    UInt32 unique = 0;
    LocalID chunk = 0;

    number("DmRecordInfo", args, DmRecordInfo(db, at, &attributes, &unique, &chunk));
    number("attributes", args, attributes);
    number("unique ID", args, which ? unique : unique & 0xFFF);
    number("has a chunk", args, chunk != 0);
}

/* Databases made, and what their first IDs have of the random number each
   draws, with the ticks and the seconds about then. */
static void seeds(void)
{
    UInt16 i, at, good = 0;

    for (i = 0; i < 8; i++) {
        UInt32 ticks, seconds, random, unique = 0, t, next, state = 1000 + i;
        LocalID id;
        DmOpenRef db;

        random = SysRandom(state);
        random = SysRandom(0);
        SysRandom(state);
        seconds = TimGetSeconds();
        ticks = TimGetTicks();
        DmCreateDatabase(0, "PLseed", 'PLpr', 'seed', false);
        next = TimGetTicks();
        id = DmFindDatabase(0, "PLseed");
        db = DmOpenDatabase(0, id, dmModeReadWrite);
        at = 0;
        DmNewRecord(db, &at, 4);
        DmRecordInfo(db, 0, 0, &unique, 0);
        DmReleaseRecord(db, 0, false);
        for (t = ticks; t <= next; t++)
            if (((random ^ t ^ seconds) << 12 & 0xFFF000) + 1 == unique) {
                good++;
                break;
            }
        DmCloseDatabase(db);
        DmDeleteDatabase(0, id);
    }
    number("first IDs as reckoned", "of 8, 7 or more", good >= 7);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmSearchStateType search;
    UInt16 card, at, i;
    LocalID id, own;
    DmOpenRef db;
    UInt32 unique = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    number("SysRandom", "first thing", SysRandom(0));
    number("SysRandom", "again", SysRandom(0));
    id = DmFindDatabase(0, "iLarnDB");
    header("installed", id);
    SysCurAppDatabase(&card, &own);
    header("the program", own);
    DmGetNextDatabaseByTypeCreator(true, &search, 'Data', 'Larn', false, &card, &own);
    number("found by type", "installed", own == id);
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 0; i < DmNumRecords(db); i++) {
        Char which[8];

        probeNumber(which, i);
        record(which, db, i, true);
    }
    at = dmMaxRecordIndex;
    number("DmNewRecord", "at the end", DmNewRecord(db, &at, 10) != 0);
    number("its index", "at the end", at);
    record("at the end", db, at, false);
    DmRecordInfo(db, at, 0, &unique, 0);
    number("DmFindRecordByID", "the new one's", DmFindRecordByID(db, unique, &i));
    number("its index", "the new one's", i);
    DmReleaseRecord(db, at, true);
    at = 0;
    DmNewRecord(db, &at, 10);
    record("at the start", db, at, false);
    DmReleaseRecord(db, at, true);
    DmCloseDatabase(db);
    header("with two more", id);
    seeds();
    probeEnd();
    return 0;
}
