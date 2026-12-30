/*
 * ExgDBWrite and ExgDBRead: a database written as a file's image through a
 * routine of the program's and read back through another: each call's size,
 * the image, and what the database read is: records secret, empty, deleted,
 * archived and longer than the reader's buffer; its information blocks;
 * one of resources; its dates kept or not; one of its name there already;
 * and each error, the routines' own among them.
 */

#include "alerts.h"

/* 3.0's; the headers have no declaration of them. */
typedef Err (*ReadProc)(void *data, UInt32 *size, void *user);
typedef Err (*WriteProc)(const void *data, UInt32 *size, void *user);
typedef Boolean (*DeleteProc)(const char *name, UInt16 version, UInt16 card, LocalID id, void *user);

extern Err DBRead(ReadProc read, DeleteProc delete, void *user, LocalID *id, UInt16 card, Boolean *reset, Boolean keep)
    SYS_TRAP(sysTrapExgDBRead);
extern Err DBWrite(WriteProc write, void *user, const char *name, LocalID id, UInt16 card)
    SYS_TRAP(sysTrapExgDBWrite);

#define ROOM 9000

typedef struct {
    UInt8 *image;
    UInt32 at, end;
    UInt16 calls, failAt; /* the call to fail, from 1; 0 for none */
    UInt16 most;          /* the most a read gives; 0 for all asked */
    Boolean deletes;
    Char *sizes; /* each call's size, listed */
} Kept;

static Kept kept;

static void called(Kept *k, UInt32 size)
{
    k->calls++;
    if (k->calls <= 24) {
        k->sizes = probeNumber(k->sizes, size);
        *k->sizes++ = ' ';
        *k->sizes = 0;
    }
}

static Err store(const void *data, UInt32 *size, void *user)
{
    Kept *k = user;

    called(k, *size);
    if (k->calls == k->failAt)
        return 77;
    if (k->at + *size <= ROOM)
        MemMove(k->image + k->at, data, *size);
    k->at += *size;
    return 0;
}

static Err fetch(void *data, UInt32 *size, void *user)
{
    Kept *k = user;

    called(k, *size);
    if (k->calls == k->failAt) {
        *size = 0;
        return 78;
    }
    if (k->most && *size > k->most)
        *size = k->most;
    if (*size > k->end - k->at)
        *size = k->end - k->at;
    MemMove(data, k->image + k->at, *size);
    k->at += *size;
    return 0;
}

static Boolean there(const char *name, UInt16 version, UInt16 card, LocalID id, void *user)
{
    Kept *k = user;
    Char *p = probeNumber(probeResult, version);

    *p++ = ' ';
    p = probeNumber(p, card);
    *p++ = ' ';
    p = probeNumber(p, id == DmFindDatabase(0, (Char *)name));
    *p++ = ' ';
    StrCopy(p, name);
    probe("there already", "", probeResult);
    if (k->deletes)
        DmDeleteDatabase(card, id);
    return k->deletes;
}

static Char sizes[300];

static void begin(void)
{
    kept.at = 0;
    kept.calls = 0;
    kept.sizes = sizes;
    sizes[0] = 0;
}

static void sizesShown(const Char *when)
{
    probe("sizes", when, sizes);
}

/* Set where some of what is read is never set: not to be shown. */
static Boolean unset;

static UInt32 summed(const UInt8 *at, UInt32 size)
{
    UInt32 sum = size;

    if (unset)
        return 0;

    while (size--)
        sum = sum * 31 + *at++;
    return sum;
}

static Err put(const Char *when, const Char *name, LocalID id, UInt16 failAt)
{
    Err err;
    Char *p;

    begin();
    kept.failAt = failAt;
    err = DBWrite(store, &kept, name, id, 0);
    kept.failAt = 0;
    kept.end = kept.at;
    p = probeNumber(probeResult, err);
    *p++ = ' ';
    p = probeNumber(p, kept.at);
    *p++ = ' ';
    probeNumber(p, kept.calls);
    probe("ExgDBWrite", when, probeResult);
    sizesShown(when);
    return err;
}

/* The image but for its dates. */
static void image(const Char *when, UInt16 list)
{
    probeHex(probeResult, kept.image, StrLen((Char *)kept.image) + 1);
    probe("image: name", when, probeResult);
    probeHex(probeResult, kept.image + 32, 4);
    probe("image: attributes and version", when, probeResult);
    probeHex(probeResult, kept.image + 48, 24);
    probe("image: number to seed", when, probeResult);
    probeHex(probeResult, kept.image + 72, list);
    probe("image: list", when, probeResult);
    probeNumber(probeResult, summed(kept.image + 78, kept.end - 78));
    probe("image: the rest", when, probeResult);
}

static Char *date(Char *p, UInt32 value)
{
    *p++ = ' ';
    if (value > 0xB0000000)
        return StrCopy(p, "now") + 3;
    return probeNumber(p, value);
}

static void shown(const Char *when, LocalID id)
{
    Char name[33], *p, args[50];
    UInt16 attributes, version, i, n;
    UInt32 created, modified, backed, number, type, creator, unique;
    LocalID info, sort, own;
    DmOpenRef db;
    UInt8 *at;

    DmDatabaseInfo(0, id, name, &attributes, &version, &created, &modified, &backed, &number, &info, &sort, &type, &creator);
    p = StrCopy(probeResult, name) + StrLen(name);
    *p++ = ' ';
    p = probeNumber(p, attributes);
    *p++ = ' ';
    p = probeNumber(p, version);
    p = date(p, created);
    p = date(p, modified);
    p = date(p, backed);
    *p++ = ' ';
    p = probeNumber(p, number);
    *p++ = ' ';
    p = probeHex(p, (UInt8 *)&type, 4);
    probeHex(p, (UInt8 *)&creator, 4);
    probe("header", when, probeResult);
    for (i = 0; i < 2; i++) {
        own = i ? sort : info;
        if (own) {
            at = MemLocalIDToLockedPtr(own, 0);
            p = probeNumber(probeResult, MemPtrSize(at));
            *p++ = ' ';
            probeNumber(p, summed(at, MemPtrSize(at)));
            MemPtrUnlock(at);
        } else
            StrCopy(probeResult, "none");
        probe(i ? "sort information" : "information", when, probeResult);
    }
    db = DmOpenDatabase(0, id, dmModeReadOnly);
    n = (attributes & dmHdrAttrResDB) ? DmNumResources(db) : DmNumRecords(db);
    for (i = 0; i < n; i++) {
        p = StrCopy(args, when) + StrLen(when);
        *p++ = ' ';
        probeNumber(p, i);
        if (attributes & dmHdrAttrResDB) {
            DmResourceInfo(db, i, &type, &version, &own);
            p = probeHex(probeResult, (UInt8 *)&type, 4);
            *p++ = ' ';
            p = probeNumber(p, version);
        } else {
            DmRecordInfo(db, i, &version, &unique, &own);
            p = probeNumber(probeResult, version);
            *p++ = ' ';
            p = probeNumber(p, unique);
        }
        if (own) {
            at = MemLocalIDToLockedPtr(own, 0);
            *p++ = ' ';
            p = probeNumber(p, MemPtrSize(at));
            *p++ = ' ';
            probeNumber(p, summed(at, MemPtrSize(at)));
            MemPtrUnlock(at);
        } else
            StrCopy(p, " none");
        probe("entry", args, probeResult);
    }
    DmCloseDatabase(db);
}

static LocalID get(const Char *when, DeleteProc delete, Boolean keep, Boolean show)
{
    LocalID id = 1;
    Boolean reset = 9;
    Err err;
    Char *p;

    begin();
    err = DBRead(fetch, delete, &kept, &id, 0, &reset, keep);
    p = probeNumber(probeResult, err);
    *p++ = ' ';
    p = probeNumber(p, id != 0);
    *p++ = ' ';
    /* With no header read, what is told of it was never set. */
    p = probeNumber(p, kept.at ? reset : 9);
    *p++ = ' ';
    p = probeNumber(p, kept.at);
    *p++ = ' ';
    probeNumber(p, kept.calls);
    probe("ExgDBRead", when, probeResult);
    sizesShown(when);
    if (id && show)
        shown(when, id);
    return id;
}

static MemHandle block(DmOpenRef db, UInt16 size, UInt16 seed)
{
    MemHandle h = DmNewHandle(db, size);
    UInt8 *at = MemHandleLock(h), bytes[64];
    UInt16 i, j, some;

    for (i = 0; i < size; i += some) {
        some = size - i < 64 ? size - i : 64;
        for (j = 0; j < some; j++)
            bytes[j] = (UInt8)((i + j) * seed + (i >> 6));
        DmWrite(at, i, bytes, some);
    }
    MemHandleUnlock(h);
    return h;
}

static void record(DmOpenRef db, UInt16 size, UInt16 seed, UInt16 attributes)
{
    UInt16 at = dmMaxRecordIndex;
    MemHandle h = block(db, size, seed);

    DmAttachRecord(db, &at, h, 0);
    DmSetRecordInfo(db, at, &attributes, 0);
}

static void dated(LocalID id, UInt16 attributes, UInt16 version, LocalID *info, LocalID *sort)
{
    UInt32 created = 1000000, modified = 2000000, backed = 3000000, number = 40;

    DmSetDatabaseInfo(0, id, 0, &attributes, &version, &created, &modified, &backed, &number, info, sort, 0, 0);
}

static LocalID made(const Char *name, Boolean resources)
{
    DmCreateDatabase(0, name, 'PLpb', 'DATA', resources);
    return DmFindDatabase(0, name);
}

static void records(void)
{
    LocalID id = made("PLimage", false), info, sort;
    Char failed[8];
    UInt16 failAt;
    DmOpenRef db = DmOpenDatabase(0, id, dmModeReadWrite);

    put("nothing in it", "PLimage", 0, 0);
    image("nothing in it", 8);
    dated(id, 0, 3, 0, 0);
    record(db, 10, 3, 0);
    record(db, 2500, 5, dmRecAttrSecret | 2);
    record(db, 1024, 7, dmRecAttrDirty);
    record(db, 30, 9, 4);
    record(db, 40, 11, 5);
    record(db, 1024, 13, 6);
    DmDeleteRecord(db, 3);
    DmArchiveRecord(db, 4);
    info = MemHandleToLocalID(block(db, 1100, 15));
    sort = MemHandleToLocalID(block(db, 21, 17));
    dated(id, dmHdrAttrBackup | dmHdrAttrResetAfterInstall, 3, &info, &sort);
    put("while it is open", "", id, 0);
    DmCloseDatabase(db);
    if (put("of records", "PLimage", 0, 0))
        return;
    image("of records", 54);
    get("over the old one", 0, true, true);
    get("one there, and to stay", there, true, false);
    kept.deletes = true;
    get("one there, and to go", there, false, true);
    kept.most = 700;
    unset = true;
    get("700 at a time", 0, true, true);
    kept.most = 0;
    unset = false;
    for (kept.failAt = 1; kept.failAt <= 20; kept.failAt += kept.failAt < 4 ? 1 : 4) {
        probeNumber(failed, kept.failAt);
        get(failed, 0, true, false);
    }
    kept.failAt = 0;
    probeNumber(probeResult, DmFindDatabase(0, "PLimage") != 0);
    probe("there after an error", "", probeResult);
    get("again", 0, true, false);
    /* A part of it alone: the sort block and no other, then neither. */
    id = DmFindDatabase(0, "PLimage");
    info = 0;
    dated(id, 0, 1, &info, 0);
    put("sort block alone", "PLimage", 0, 0);
    get("sort block alone", 0, true, true);
    id = DmFindDatabase(0, "PLimage");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    info = MemHandleToLocalID(block(db, 1500, 19));
    sort = 0;
    dated(id, 0, 1, &info, &sort);
    while (DmNumRecords(db))
        DmRemoveRecord(db, 0);
    DmCloseDatabase(db);
    put("a block and no records", "PLimage", 0, 0);
    get("a block and no records", 0, true, true);
    for (failAt = 1; failAt <= 3; failAt++) {
        probeNumber(failed, failAt);
        put(failed, "PLimage", 0, failAt);
    }
    DmDeleteDatabase(0, DmFindDatabase(0, "PLimage"));
}

static void resource(DmOpenRef db, UInt32 type, UInt16 id, UInt16 size)
{
    MemHandle h = DmNewResource(db, type, id, size);

    DmSet(MemHandleLock(h), 0, size, (UInt8)(id + 1));
    MemHandleUnlock(h);
    DmReleaseResource(h);
}

static void resources(void)
{
    LocalID id = made("PLres", true);
    DmOpenRef db = DmOpenDatabase(0, id, dmModeReadWrite);

    resource(db, 'aaaa', 1000, 12);
    resource(db, 'bbbb', 1, 3000);
    resource(db, 'aaaa', 2, 7);
    DmCloseDatabase(db);
    dated(id, dmHdrAttrResDB, 1, 0, 0);
    put("of resources", "PLres", 0, 0);
    image("of resources", 36);
    get("of resources", 0, false, true);
    DmDeleteDatabase(0, DmFindDatabase(0, "PLres"));
}

static void wrong(void)
{
    UInt16 i;

    put("none of the name", "PLnone", 0, 0);
    MemSet(kept.image, 200, 0);
    for (i = 0; i < 32; i++)
        kept.image[i] = 'n';
    kept.end = 80;
    get("a name of 32", 0, true, false);
    kept.image[31] = 0;
    if (!get("a name of 31", 0, true, true))
        return;
    kept.end = 72;
    kept.image[36] = 1;
    DmDeleteDatabase(0, DmFindDatabase(0, (Char *)kept.image));
    kept.image[0] = 0;
    kept.end = 80;
    if (get("no name", 0, true, false))
        DmDeleteDatabase(0, DmFindDatabase(0, ""));
}

/* What a database's deletion gives back of the storage heap, with each
   information block of a thousand bytes and without. */
static void freed(void)
{
    static const Char *const with[] = { "neither block", "the first block", "both blocks" };
    UInt32 before, after, most;
    LocalID id, info, sort;
    DmOpenRef db;
    UInt16 i;

    for (i = 0; i < 3; i++) {
        id = made("PLfree", false);
        db = DmOpenDatabase(0, id, dmModeReadWrite);
        info = i > 0 ? MemHandleToLocalID(block(db, 1000, 3)) : 0;
        sort = i > 1 ? MemHandleToLocalID(block(db, 1000, 5)) : 0;
        dated(id, 0, 1, &info, &sort);
        DmCloseDatabase(db);
        MemHeapFreeBytes(1, &before, &most);
        DmDeleteDatabase(0, id);
        MemHeapFreeBytes(1, &after, &most);
        probeNumber(probeResult, after - before);
        probe("freed", with[i], probeResult);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    kept.image = MemPtrNew(ROOM);
    alertsOpen();
    records();
    resources();
    wrong();
    freed();
    alertsClose();
    MemPtrFree(kept.image);
    probeEnd();
    return 0;
}
