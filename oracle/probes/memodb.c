/*
 * What Memo Pad asks before its first screen, asked on its own: the
 * system's preferences and Memo Pad's, the exchange manager's
 * registration, and MemoDB as the reset made it -- its records' attributes,
 * IDs and sizes, their bytes and the app info's by CRC only, for what they
 * say is the ROM's -- its categories' names, and the Data Manager's
 * routines by category.
 */

#include "probe.h"
#include "picture.h"

#define ALL dmAllCategories

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void two(Char *out, const Char *what, Int32 a, Int32 b)
{
    StrCopy(out, what);
    out += StrLen(out);
    *out++ = ' ';
    out = probeNumber(out, a);
    *out++ = ' ';
    probeNumber(out, b);
}

static void bytes(const Char *function, const Char *args, const void *p, UInt16 n)
{
    probeHex(probeResult, (const UInt8 *)p, n);
    probe(function, args, probeResult);
}

static void hashed(const Char *function, const Char *args, const void *p, UInt32 n)
{
    Char *q = probeNumber(probeResult, (Int32)n);

    *q++ = ' ';
    probeNumber(q, (Int32)crc32((const UInt8 *)p, (UInt16)n));
    probe(function, args, probeResult);
}

static void preferences(void)
{
    UInt8 buffer[96];
    UInt16 size;
    Int16 version;

    probeNote("preferences");
    MemSet(buffer, sizeof buffer, 0xAA);
    PrefGetPreferences((SystemPreferencesPtr)buffer);
    bytes("system", "", buffer, sizeof buffer);

    MemSet(buffer, sizeof buffer, 0xAA);
    size = 32;
    version = PrefGetAppPreferences('memo', 0, buffer, &size, true);
    number("memo", "saved", version);
    number("memo size", "saved", size);
    bytes("memo bytes", "saved", buffer, 32);
    size = 32;
    version = PrefGetAppPreferences('memo', 0, buffer, &size, false);
    number("memo", "unsaved", version);
    number("memo size", "unsaved", size);

    number("exchange", "TXT", ExgRegisterData('memo', exgRegExtensionID, "TXT"));
}

static void records(DmOpenRef db)
{
    UInt16 count = DmNumRecords(db), i, attr;
    UInt32 unique;
    LocalID chunk;
    MemHandle h;
    Char args[24];

    number("records", "", count);
    for (i = 0; i < count; i++) {
        two(args, "record", i, 0);
        attr = 0;
        unique = 0;
        number("info", args, DmRecordInfo(db, i, &attr, &unique, &chunk));
        number("attributes", args, attr);
        number("unique", args, (Int32)unique);
        h = DmQueryRecord(db, i);
        if (h) {
            hashed("bytes", args, MemHandleLock(h), MemHandleSize(h));
            MemHandleUnlock(h);
        }
    }
}

static void categories(DmOpenRef db)
{
    LocalID id;
    UInt16 card, i;
    LocalID appInfo = 0;
    Char name[dmCategoryLength], args[24];
    void *p;

    DmOpenDatabaseInfo(db, &id, 0, 0, &card, 0);
    DmDatabaseInfo(card, id, 0, 0, 0, 0, 0, 0, 0, &appInfo, 0, 0, 0);
    number("app info", "", appInfo != 0);
    if (appInfo) {
        p = MemLocalIDToLockedPtr(appInfo, card);
        hashed("app info bytes", "", p, MemPtrSize(p));
        MemPtrUnlock(p);
    }
    for (i = 0; i < dmRecNumCategories; i++) {
        two(args, "category", i, 0);
        MemSet(name, sizeof name, 0);
        CategoryGetName(db, i, name);
        probe("name", args, name);
    }
}

static void byCategory(DmOpenRef db)
{
    UInt16 categories[3] = {ALL, 0, 1}, c, index, start;
    Int16 offset, direction;
    Char args[32];
    MemHandle h;
    Err err;

    for (c = 0; c < 3; c++) {
        two(args, "in", categories[c], 0);
        number("count", args, DmNumRecordsInCategory(db, categories[c]));
        for (start = 0; start < 3; start++) {
            index = start;
            h = DmQueryNextInCategory(db, &index, categories[c]);
            two(args, "next", categories[c], start);
            number("found", args, h != 0);
            number("index", args, index);
            /* Past the last record it is fatal. */
            if (start < DmNumRecords(db)) {
                two(args, "position", categories[c], start);
                number("at", args, DmPositionInCategory(db, start, categories[c]));
            }
        }
        for (start = 0; start < 2; start++)
            for (offset = 0; offset < 3; offset++)
                for (direction = 0; direction < 2; direction++) {
                    index = start;
                    err = DmSeekRecordInCategory(db, &index, offset,
                                                 direction ? dmSeekBackward : dmSeekForward,
                                                 categories[c]);
                    StrCopy(args, "seek ");
                    two(args + 5, direction ? "back" : "on", categories[c], start);
                    StrCat(args, " by ");
                    probeNumber(args + StrLen(args), offset);
                    number("err", args, err);
                    number("index", args, index);
                }
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef db;
    LocalID id;
    UInt16 card, attributes = 0, version = 0;
    UInt32 modifications = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    preferences();

    probeNote("memodb");
    db = DmOpenDatabaseByTypeCreator('DATA', 'memo', dmModeReadOnly);
    number("opened", "", db != 0);
    if (db) {
        DmOpenDatabaseInfo(db, &id, 0, 0, &card, 0);
        DmDatabaseInfo(card, id, 0, &attributes, &version, 0, 0, 0, &modifications,
                       0, 0, 0, 0);
        number("attributes", "", attributes);
        number("version", "", version);
        number("modifications", "", (Int32)modifications);
        records(db);
        /* Past the last record, as Memo Pad asks with no record chosen. */
        number("query", "past", DmQueryRecord(db, DmNumRecords(db)) != 0);
        number("last error", "past", DmGetLastErr());
        number("query", "none", DmQueryRecord(db, 0xFFFF) != 0);
        number("last error", "none", DmGetLastErr());
        categories(db);
        byCategory(db);
        number("closed", "", DmCloseDatabase(db));
    }
    probeNumber(probeResult, DmGetLastErr());
    probe("last error", "", probeResult);
    picture("end");

    probeEnd();
    return 0;
}
