/*
 * File streams: FileOpen in each mode, of a file there and not, of a
 * database that is no stream and of another type; FileWrite, FileRead,
 * FileSeek, FileTell, FileTruncate, FileControl's operations, FileEOF and
 * FileError; what they leave in the database; read destructively, appended
 * to, temporary; and each wrong call's error.
 */

#include "alerts.h"
#include <FileStream.h>

static Err err;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* An answer, and the error by pointer. */
static void answered(const Char *function, const Char *args, Int32 value)
{
    Char *p = probeNumber(probeResult, value);

    *p++ = ' ';
    probeNumber(p, err);
    probe(function, args, probeResult);
    err = 99;
}

/* Where a stream is, its size, and its three errors. */
static void state(const Char *when, FileHand f)
{
    Int32 size = -1, at;
    Char *p;

    err = 99;
    at = FileTell(f, &size, &err);
    p = probeNumber(probeResult, at);
    *p++ = ' ';
    p = probeNumber(p, size);
    *p++ = ' ';
    p = probeNumber(p, err);
    *p++ = ' ';
    p = probeNumber(p, FileEOF(f));
    *p++ = ' ';
    p = probeNumber(p, FileError(f));
    *p++ = ' ';
    p = probeNumber(p, FileGetLastError(f));
    *p++ = ' ';
    probeNumber(p, FileGetLastError(f));
    probe("state", when, probeResult);
}

static FileHand opened(const Char *when, const Char *name, UInt32 type, UInt32 creator, UInt32 mode)
{
    FileHand f;

    err = 99;
    f = FileOpen(0, (Char *)name, type, creator, mode, &err);
    answered("FileOpen", when, f != 0);
    return f;
}

/* The database's records: each one's size, and its first twelve bytes. */
static void blocks(const Char *when, const Char *name)
{
    LocalID id = DmFindDatabase(0, name);
    DmOpenRef db;
    UInt32 type, creator;
    UInt16 attributes, i, n;
    Char args[40], *p;
    UInt8 *at;
    MemHandle h;

    if (!id) {
        probe("database", when, "none");
        return;
    }
    DmDatabaseInfo(0, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, &type, &creator);
    p = probeNumber(probeResult, attributes);
    *p++ = ' ';
    p = probeHex(p, (UInt8 *)&type, 4);
    *p++ = ' ';
    probeHex(p, (UInt8 *)&creator, 4);
    probe("database", when, probeResult);
    db = DmOpenDatabase(0, id, dmModeReadOnly);
    n = DmNumRecords(db);
    for (i = 0; i < n; i++) {
        StrCopy(args, when);
        StrCat(args, " ");
        probeNumber(args + StrLen(args), i);
        h = DmQueryRecord(db, i);
        p = probeNumber(probeResult, MemHandleSize(h));
        *p++ = ' ';
        at = MemHandleLock(h);
        probeHex(p, at, 12);
        MemHandleUnlock(h);
        probe("block", args, probeResult);
    }
    DmCloseDatabase(db);
}

static UInt8 *buffer;

static void read(const Char *when, FileHand f, Int32 size, Int32 count)
{
    Int32 got, i;
    UInt32 sum = 0;
    Char *p;

    MemSet(buffer, 5000, 0);
    err = 99;
    got = FileRead(f, buffer, size, count, &err);
    for (i = 0; i < 5000; i++)
        sum = sum * 31 + buffer[i];
    p = probeNumber(probeResult, got);
    *p++ = ' ';
    p = probeNumber(p, err);
    *p++ = ' ';
    p = probeHex(p, buffer, 8);
    *p++ = ' ';
    probeNumber(p, sum);
    probe("FileRead", when, probeResult);
}

static void pattern(UInt16 count)
{
    UInt16 i;

    for (i = 0; i < count; i++)
        buffer[i] = (UInt8)(i * 7 + (i >> 8) + 1);
}

static void small(void)
{
    FileHand f;
    Boolean created = 9;
    DmOpenRef db = 0;
    UInt32 length = 1;

    opened("to read, none there", "PLs", 0, 0, fileModeReadOnly);
    f = opened("to write", "PLs", 0, 0, fileModeReadWrite);
    state("new", f);
    number("FileControl", "created", FileControl(fileOpGetCreatedStatus, f, &created, &length));
    number("FileControl", "created is", created);
    length = 4;
    number("FileControl", "database", FileControl(fileOpGetOpenDbRef, f, &db, &length));
    number("FileControl", "its records", db ? DmNumRecords(db) : -1);
    number("FileControl", "database, a wrong size", (length = 2, FileControl(fileOpGetOpenDbRef, f, &db, &length)));
    number("FileControl", "none", FileControl(fileOpNone, f, 0, 0));
    err = 99;
    answered("FileWrite", "4 of 6", FileWrite(f, "abcdefghijklmnopqrstuvwxyz", 6, 4, &err));
    state("written", f);
    read("at the end", f, 1, 10);
    state("read at the end", f);
    number("FileClearerr", "", FileClearerr(f));
    state("cleared", f);
    number("FileSeek", "5 from the start", FileSeek(f, 5, fileOriginBeginning));
    read("3 of 4", f, 4, 3);
    read("the rest and more", f, 4, 3);
    state("read past", f);
    number("FileSeek", "-3 from the end", FileSeek(f, -3, fileOriginEnd));
    number("FileSeek", "-2 from there", FileSeek(f, -2, fileOriginCurrent));
    state("sought", f);
    number("FileSeek", "before the start", FileSeek(f, -30, fileOriginCurrent));
    state("before the start", f);
    FileClearerr(f);
    number("FileSeek", "of no origin", FileSeek(f, 0, 7));
    answered("FileWrite", "nothing", FileWrite(f, "a", 0, 4, &err));
    answered("FileWrite", "less than nothing", FileWrite(f, "a", -1, 4, &err));
    answered("FileWrite", "over", FileWrite(f, "XY", 1, 2, &err));
    number("FileRewind", "", (FileRewind(f), 0));
    read("all", f, 1, 100);
    number("FileTruncate", "to 9", FileTruncate(f, 9));
    state("truncated", f);
    number("FileTruncate", "to more", FileTruncate(f, 90));
    number("FileFlush", "", FileFlush(f));
    number("FileDelete", "open", FileDelete(0, "PLs"));
    number("FileClose", "", FileClose(f));
    blocks("written", "PLs");
    f = opened("to read", "PLs", 0, 0, fileModeReadOnly);
    length = 1;
    FileControl(fileOpGetCreatedStatus, f, &created, &length);
    number("FileControl", "created is, there before", created);
    answered("FileWrite", "to one to read", FileWrite(f, "a", 1, 1, &err));
    state("written to one to read", f);
    number("FileTruncate", "of one to read", FileTruncate(f, 2));
    number("FileSeek", "past the end, to read", FileSeek(f, 50, fileOriginBeginning));
    number("FileControl", "destructive, to read", FileControl(fileOpDestructiveReadMode, f, 0, 0));
    number("FileClose", "to read", FileClose(f));
}

static void big(void)
{
    FileHand f = opened("a big one", "PLbig", 'DATA', 'PLpb', fileModeReadWrite | fileModeAnyTypeCreator);

    pattern(5000);
    err = 99;
    answered("FileWrite", "5000", FileWrite(f, buffer, 1000, 5, &err));
    answered("FileWrite", "3192 more", FileWrite(f, buffer, 8, 399, &err));
    state("8192", f);
    number("FileSeek", "4090", FileSeek(f, 4090, fileOriginBeginning));
    read("over a block's end", f, 1, 20);
    number("FileSeek", "4094", FileSeek(f, 4094, fileOriginBeginning));
    answered("FileWrite", "over a block's end", FileWrite(f, "0123456789", 1, 10, &err));
    number("FileSeek", "9000, past the end", FileSeek(f, 9000, fileOriginBeginning));
    state("grown", f);
    number("FileClose", "big", FileClose(f));
    f = opened("again to update", "PLbig", 'DATA', 'PLpb', fileModeUpdate);
    number("FileSeek", "4090", FileSeek(f, 4090, fileOriginBeginning));
    read("over a block's end, again", f, 1, 20);
    number("FileTruncate", "to 4096", FileTruncate(f, 4096));
    state("4096", f);
    number("FileClose", "4096", FileClose(f));
    blocks("4096", "PLbig");
    f = opened("to append", "PLbig", 'DATA', 'PLpb', fileModeAppend);
    state("to append", f);
    answered("FileWrite", "appended", FileWrite(f, "tail", 1, 4, &err));
    state("appended", f);
    number("FileSeek", "4092", FileSeek(f, 4092, fileOriginBeginning));
    read("the tail", f, 1, 20);
    number("FileClose", "appended", FileClose(f));
    blocks("appended", "PLbig");
    f = opened("to use up", "PLbig", 'DATA', 'PLpb', fileModeUpdate);
    number("FileControl", "destructive", FileControl(fileOpDestructiveReadMode, f, 0, 0));
    read("used up", f, 1, 4000);
    state("some used up", f);
    read("used up over a block's end", f, 1, 98);
    state("a block used up", f);
    number("FileSeek", "one being used up", FileSeek(f, 0, fileOriginBeginning));
    answered("FileWrite", "one being used up", FileWrite(f, "a", 1, 1, &err));
    number("FileClose", "used up", FileClose(f));
    blocks("used up", "PLbig");
}

static void wrong(void)
{
    FileHand f, g;

    opened("no name", "", 0, 0, fileModeReadOnly);
    opened("no mode", "PLs", 0, 0, 0);
    opened("two modes", "PLs", 0, 0, fileModeReadOnly | fileModeAppend);
    opened("a bit unknown", "PLs", 0, 0, fileModeReadOnly | 1);
    opened("another type", "PLs", 'zzzz', 0, fileModeReadOnly);
    opened("another creator", "PLs", 0, 'zzzz', fileModeReadOnly);
    f = opened("another type, any will do", "PLs", 'zzzz', 'yyyy', fileModeReadOnly | fileModeAnyTypeCreator);
    opened("open already, to write", "PLs", 0, 0, fileModeReadWrite);
    g = opened("open already, to update", "PLs", 0, 0, fileModeUpdate);
    FileClose(g);
    FileClose(f);
    opened("not to be overwritten", "PLs", 0, 0, fileModeReadWrite | fileModeDontOverwrite);
    DmCreateDatabase(0, "PLdb", 'PLpb', 'DATA', false);
    opened("no stream", "PLdb", 0, 0, fileModeReadOnly);
    DmDeleteDatabase(0, DmFindDatabase(0, "PLdb"));
    number("FileClose", "nil", FileClose(0));
    number("FileSeek", "nil", FileSeek(0, 0, fileOriginBeginning));
    number("FileDelete", "none there", FileDelete(0, "PLnone"));
    f = opened("temporary", "PLtemp", 0, 0, fileModeReadWrite | fileModeTemporary);
    blocks("temporary, open", "PLtemp");
    number("FileClose", "temporary", FileClose(f));
    blocks("temporary, closed", "PLtemp");
    f = opened("written over", "PLs", 0, 0, fileModeReadWrite);
    ALERTS("FileWrite", "nil", FileWrite(f, 0, 1, 1, &err));
    ALERTS("FileRead", "nil", FileRead(f, 0, 1, 1, &err));
    number("FileClose", "written over", FileClose(f));
    blocks("written over", "PLs");
}

/* A stream read into a record, over a block's end. */
static void stored(void)
{
    FileHand f = opened("to read into a record", "PLst", 'DATA', 'PLpb', fileModeReadWrite);
    DmOpenRef db;
    UInt16 at = 0;
    MemHandle h;
    UInt8 *record;

    pattern(5000);
    FileWrite(f, buffer, 1, 5000, &err);
    FileSeek(f, 4091, fileOriginBeginning);
    DmCreateDatabase(0, "PLrec", 'PLpb', 'DATA', false);
    db = DmOpenDatabase(0, DmFindDatabase(0, "PLrec"), dmModeReadWrite);
    h = DmNewRecord(db, &at, 20);
    record = MemHandleLock(h);
    DmSet(record, 0, 20, 0xEE);
    err = 99;
    answered("FileDmRead", "5 of 3 at 4", FileDmRead(f, record, 4, 3, 5, &err));
    probeHex(probeResult, record, 20);
    probe("FileDmRead", "the record", probeResult);
    MemHandleUnlock(h);
    DmReleaseRecord(db, at, true);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, DmFindDatabase(0, "PLrec"));
    FileClose(f);
    FileDelete(0, "PLst");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    buffer = MemPtrNew(5000);
    alertsOpen();
    small();
    big();
    wrong();
    stored();
    number("FileDelete", "small", FileDelete(0, "PLs"));
    number("FileDelete", "big", FileDelete(0, "PLbig"));
    alertsClose();
    MemPtrFree(buffer);
    probeEnd();
    return 0;
}
