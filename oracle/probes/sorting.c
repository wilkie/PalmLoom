/*
 * Records detached and attached, as Memo Pad moves a memo to its place,
 * and DmFindSortPosition's search, told by a comparator that writes down
 * what it is asked: the modification number after each, the attributes
 * and IDs the records are left with, and the positions found among
 * records of the probe's own, deleted ones too.
 */

#include "probe.h"

static Char asked[96];

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static UInt32 modifications(DmOpenRef db)
{
    LocalID id;
    UInt16 card;
    UInt32 n = 0;

    DmOpenDatabaseInfo(db, &id, 0, 0, &card, 0);
    DmDatabaseInfo(card, id, 0, 0, 0, 0, 0, 0, &n, 0, 0, 0, 0);
    return n;
}

static void records(DmOpenRef db, const Char *when)
{
    UInt16 i, n = DmNumRecords(db), attr;
    UInt32 unique;
    MemHandle h;
    Char args[40], *p;

    number("modifications", when, (Int32)modifications(db));
    number("records", when, n);
    for (i = 0; i < n; i++) {
        StrCopy(args, when);
        p = args + StrLen(args);
        *p++ = ' ';
        probeNumber(p, i);
        DmRecordInfo(db, i, &attr, &unique, 0);
        number("attributes", args, attr);
        number("unique", args, (Int32)(unique & 0xFFF));
        h = DmQueryRecord(db, i);
        if (h) {
            probe("text", args, MemHandleLock(h));
            MemHandleUnlock(h);
        }
    }
}

static Int16 compare(void *a, void *b, Int16 other, SortRecordInfoPtr ai,
                     SortRecordInfoPtr bi, MemHandle appInfo)
{
    Char *p = asked + StrLen(asked);

    *p++ = *(Char *)b;
    *p++ = ai ? '+' : '-';
    *p++ = bi ? (Char)('0' + (bi->attributes >> 4)) : '-';
    *p++ = (Char)('0' + other);
    *p++ = appInfo ? 'A' : '-';
    *p++ = ' ';
    *p = 0;
    return StrCompare((Char *)a, (Char *)b);
}

static void add(DmOpenRef db, UInt16 at, const Char *text)
{
    MemHandle h = DmNewRecord(db, &at, StrLen(text) + 1);

    DmWrite(MemHandleLock(h), 0, text, StrLen(text) + 1);
    MemHandleUnlock(h);
    DmReleaseRecord(db, at, true);
}

static void find(DmOpenRef db, const Char *text)
{
    SortRecordInfoType info;
    Char args[24];
    UInt16 at;

    StrCopy(args, "find ");
    StrCat(args, text);
    MemSet(&info, sizeof info, 0);
    asked[0] = 0;
    at = DmFindSortPosition(db, (void *)text, &info, (DmComparF *)compare, 3);
    number("position", args, at);
    probe("asked", args, asked);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef db;
    LocalID id;
    MemHandle h, old;
    UInt16 at, attr;
    UInt32 unique;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    DmCreateDatabase(0, "PalmLoom sorting", 'PLsr', 'DATA', false);
    id = DmFindDatabase(0, "PalmLoom sorting");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    add(db, 0, "b");
    add(db, 1, "d");
    add(db, 2, "f");
    add(db, 3, "h");
    add(db, 4, "j");
    records(db, "made");

    probeNote("search");
    find(db, "a");
    find(db, "c");
    find(db, "d");
    find(db, "e");
    find(db, "i");
    find(db, "k");

    probeNote("detach");
    DmRecordInfo(db, 1, &attr, &unique, 0);
    h = 0;
    err = DmDetachRecord(db, 1, &h);
    number("err", "detach", err);
    number("handle", "detach", h != 0);
    records(db, "detached");
    number("err", "lasterr", DmGetLastErr());

    probeNote("attach");
    at = 3;
    old = 0;
    err = DmAttachRecord(db, &at, h, 0);
    number("err", "attach", err);
    number("at", "attach", at);
    records(db, "attached");
    number("err", "set info", DmSetRecordInfo(db, at, &attr, &unique));
    records(db, "set");

    probeNote("replace");
    h = DmNewHandle(db, 2);
    DmWrite(MemHandleLock(h), 0, "z", 2);
    MemHandleUnlock(h);
    at = 0;
    err = DmAttachRecord(db, &at, h, &old);
    number("err", "replace", err);
    number("old", "replace", old != 0);
    records(db, "replaced");
    if (old)
        MemHandleFree(old);

    probeNote("past");
    h = 0;
    at = 9;
    DmDetachRecord(db, 4, &h);
    err = DmAttachRecord(db, &at, h, 0);
    number("err", "past", err);
    number("at", "past", at);
    records(db, "past");

    probeNote("deleted");
    DmDeleteRecord(db, 1);
    records(db, "deleted");
    find(db, "c");
    find(db, "e");
    find(db, "y");

    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    probeEnd();
    return 0;
}
