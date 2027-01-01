/*
 * 150 calls on up to three file streams in a pseudo-random order, seed 1:
 * opened in each mode, written and read by pieces of every size up to
 * past a block's 4,096 bytes, sought, truncated, flushed, used up as read,
 * closed and deleted. Each record is the step, the stream and the numbers
 * asked for; the answer, the error, where the stream then is, its size,
 * its end and its error, and what was read, summed. After a stream is
 * closed, its database's records, each by its size and first bytes.
 */

#include "probe.h"
#include <FileStream.h>

#define BUFFER 6000

static UInt32 seed = 1UL;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static FileHand files[3];
static UInt8 *buffer;
static UInt8 mark;
static const Char *const names[3] = { "Zoo one", "Zoo two", "Zoo three" };
static const UInt32 modes[6] = { fileModeReadOnly, fileModeReadWrite, fileModeUpdate, fileModeAppend, fileModeUpdate, fileModeAppend };
static const UInt16 sizes[8] = { 1, 2, 7, 64, 500, 1000, 3000, 4096 };

/* A closed stream's database. */
static void blocks(UInt16 which)
{
    LocalID id = DmFindDatabase(0, names[which]);
    DmOpenRef db;
    UInt16 i, n;

    if (!id) {
        probe("database", names[which], "none");
        return;
    }
    db = DmOpenDatabase(0, id, dmModeReadOnly);
    n = DmNumRecords(db);
    probeNumber(probeResult, n);
    probe("database", names[which], probeResult);
    for (i = 0; i < n; i++) {
        MemHandle h = DmQueryRecord(db, i);
        Char *p = next(probeResult, MemHandleSize(h));

        probeHex(p, MemHandleLock(h), 12);
        MemHandleUnlock(h);
        probe("block", names[which], probeResult);
    }
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static Char args[60];
    UInt16 step, i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    buffer = MemPtrNew(BUFFER);
    for (step = 0; step < 150; step++) {
        UInt16 which = any(3), call = any(24), mode = any(6), flag = any(8), close = false;
        Int32 size = sizes[any(8)], count = any(5), by = any(10000), answer = -1, whole = -1, at;
        FileHand f = files[which];
        UInt32 sum = 0;
        Err err = 99, told = 99;
        const Char *name;
        Char *p = args;

        if (size * count > BUFFER)
            count = BUFFER / size;
        if (!f)
            call = call == 23 ? 23 : 0;
        else if (call == 0)
            call = 1;
        p = next(p, step);
        p = next(p, which);
        switch (call) {
        case 0: {
            UInt32 asked = modes[mode];

            if (flag == 0)
                asked |= fileModeDontOverwrite;
            else if (flag == 1)
                asked |= fileModeLeaveOpen;
            else if (flag == 2)
                asked |= fileModeExclusive;
            else if (flag == 3)
                asked |= fileModeAnyTypeCreator;
            else if (flag == 4)
                asked |= fileModeTemporary;
            name = "FileOpen";
            p = next(p, mode);
            next(p, flag);
            f = FileOpen(0, (Char *)names[which], flag == 5 ? 'zooA' : 0, 0, asked, &err);
            answer = f != 0;
            files[which] = f = err ? 0 : f;
            break;
        }
        case 1: case 2: case 3: case 4: case 5: case 6: case 7:
            name = "FileWrite";
            p = next(p, size);
            next(p, count);
            mark += 37;
            for (i = 0; i < size * count; i++)
                buffer[i] = (UInt8)(i * 7 + (i >> 8) + mark);
            answer = FileWrite(f, buffer, size, count, &err);
            break;
        case 8: case 9: case 10: case 11: case 12: case 13:
            name = "FileRead";
            p = next(p, size);
            next(p, count);
            MemSet(buffer, BUFFER, 0);
            answer = FileRead(f, buffer, size, count, &err);
            for (i = 0; i < BUFFER; i++)
                sum = sum * 31 + buffer[i];
            break;
        case 14: case 15: case 16: case 17:
            /* Never past the end of one that would grow: what it grows by is not set. */
            FileTell(f, &whole, &told);
            at = by % (whole + 1);
            name = "FileSeek";
            p = next(p, flag);
            next(p, at);
            if (flag < 4)
                answer = FileSeek(f, at, fileOriginBeginning);
            else if (flag < 6)
                answer = FileSeek(f, -at, fileOriginEnd);
            else if (flag == 6)
                answer = FileSeek(f, -at, fileOriginCurrent);
            else
                answer = FileSeek(f, -1 - at, fileOriginBeginning);
            break;
        case 18:
            FileTell(f, &whole, &told);
            at = by % (whole + 1);
            name = "FileTruncate";
            next(p, at);
            answer = FileTruncate(f, at);
            break;
        case 19:
            name = "FileClearerr";
            answer = FileClearerr(f);
            break;
        case 20:
            if (flag < 2) {
                name = "destructive";
                answer = FileControl(fileOpDestructiveReadMode, f, 0, 0);
            } else {
                name = "FileFlush";
                answer = FileFlush(f);
            }
            break;
        case 21: case 22:
            name = "FileClose";
            answer = FileClose(f);
            files[which] = f = 0;
            close = true;
            break;
        default:
            name = "FileDelete";
            answer = FileDelete(0, (Char *)names[which]);
            break;
        }
        p = next(probeResult, answer);
        p = next(p, err);
        if (f) {
            told = 99;
            whole = -1;
            at = FileTell(f, &whole, &told);
            p = next(p, at);
            p = next(p, whole);
            p = next(p, told);
            p = next(p, FileEOF(f));
            p = next(p, FileError(f));
        }
        if (sum)
            next(p, sum);
        probe(name, args, probeResult);
        if (close)
            blocks(which);
    }
    for (i = 0; i < 3; i++) {
        if (files[i])
            FileClose(files[i]);
        blocks(i);
        FileDelete(0, (Char *)names[i]);
    }
    MemPtrFree(buffer);
    probeEnd();
    return 0;
}
