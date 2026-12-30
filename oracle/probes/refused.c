/*
 * Calls PalmLoom refused for want of a measurement: alarms of another
 * card; an array of no strings; chunks of other heaps and attributes; a
 * chunk locked past its count; the free bytes of heaps there are not; the
 * memory debugging flags; DlkControl's other operations; SndPlaySmf's other
 * commands and of what is no tune; the owners' numbers used up; a record
 * and a resource resized to more than a chunk holds, and to nothing; a
 * resource's owner set.
 */

#include "alerts.h"

extern MemPtr chunkNew(UInt16 heap, UInt32 size, UInt16 attr)
    SYS_TRAP(sysTrapMemChunkNew);
extern Err dlkControl(UInt8 op, void *one, void *two)
    SYS_TRAP(sysTrapDlkControl);
extern Err setDebug(UInt16 flags)
    SYS_TRAP(sysTrapMemSetDebugMode);
extern UInt16 getDebug(void)
    SYS_TRAP(sysTrapMemDebugMode);
extern Err playSmf(void *channel, UInt8 command, UInt8 *tune, void *options, void *range, void *callbacks, Boolean wait)
    SYS_TRAP(sysTrapSndPlaySmf);
extern UInt16 newOwner(void)
    SYS_TRAP(sysTrapSysNewOwnerID);
extern Err freeOwned(UInt16 heap, UInt16 owner)
    SYS_TRAP(sysTrapMemHeapFreeByOwnerID);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void chunk(const Char *args, UInt16 heap, UInt16 attr)
{
    MemPtr p = 0;

    ALERTS("MemChunkNew", args, (p = chunkNew(heap, 20, attr)) != 0);
    if (!p)
        return;
    if (attr & 0x0200) {
        number("its size", args, MemPtrSize(p));
        number("its heap", args, MemPtrHeapID(p));
        /* The flags and size, the locks and owner. */
        number("its header", args, *(Int32 *)((UInt8 *)p - 8));
        number("its locks and owner", args, *((UInt8 *)p - 4));
        MemPtrFree(p);
    } else {
        number("its size", args, MemHandleSize((MemHandle)p));
        number("its locks", args, MemHandleLockCount((MemHandle)p));
        MemHandleFree((MemHandle)p);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt8 ops[] = { 0, 1, 2, 4, 6, 7, 8 };
    static UInt8 tune[] = {
        'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 96,
        'M', 'T', 'r', 'k', 0, 0, 0, 12, 0, 0x90, 60, 64, 10, 0x80, 60, 0, 0, 0xFF, 0x2F, 0
    };
    UInt16 card;
    LocalID self, id;
    UInt32 reference = 77, now = TimGetSeconds(), free_, largest;
    UInt32 options[4];
    UInt8 buffer[64];
    Char args[16];
    DmOpenRef db;
    MemHandle h;
    UInt16 at = dmMaxRecordIndex, i, changed;
    UInt32 number_;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    alertsOpen();
    SysCurAppDatabase(&card, &self);
    ALERTS("AlmSetAlarm", "of card 1", AlmSetAlarm(1, self, 5, now + 5000, true));
    ALERTS("AlmGetAlarm", "of card 1", AlmGetAlarm(1, self, &reference) - now);
    number("its reference", "of card 1", reference);
    ALERTS("AlmGetAlarm", "of card 0", AlmGetAlarm(0, self, &reference));
    ALERTS("AlmSetAlarm", "of card 0 too", AlmSetAlarm(0, self, 6, now + 6000, true));
    ALERTS("AlmGetAlarm", "of card 1 still", AlmGetAlarm(1, self, &reference) - now);
    ALERTS("AlmSetAlarm", "of card 0 taken away", AlmSetAlarm(0, self, 0, 0, true));
    ALERTS("AlmGetAlarm", "of card 1 still", AlmGetAlarm(1, self, &reference) - now);
    ALERTS("AlmSetAlarm", "of card 1 taken away", AlmSetAlarm(1, self, 0, 0, true));
    ALERTS("AlmGetAlarm", "of card 1 after", AlmGetAlarm(1, self, &reference));

    ALERTS("SysFormPointerArrayToStrings", "none", SysFormPointerArrayToStrings("a", 0) != 0);

    chunk("heap 0, owner 3", 0, 0x0003);
    chunk("heap 0, fixed", 0, 0x0200);
    chunk("heap 0, fixed, owner 3", 0, 0x0203);
    chunk("heap 1, fixed, owner 3", 1, 0x0203);
    chunk("heap 0, 1000", 0, 0x1000);
    chunk("heap 0, fixed, at the end", 0, 0x0A00);
    chunk("heap 0, at the start", 0, 0x0400);
    chunk("heap 9", 9, 0);

    h = MemHandleNew(10);
    for (i = 0; i < 14; i++)
        MemHandleLock(h);
    ALERTS("MemHandleLock", "the 15th", MemHandleLock(h) != 0);
    number("its locks", "after 15", MemHandleLockCount(h));
    ALERTS("MemHandleLock", "the 16th", MemHandleLock(h) != 0);
    number("its locks", "after 16", MemHandleLockCount(h));
    ALERTS("MemHandleUnlock", "one", MemHandleUnlock(h));
    number("its locks", "after an unlock", MemHandleLockCount(h));
    ALERTS("MemHandleFree", "locked", MemHandleFree(h));

    free_ = largest = 1;
    ALERTS("MemHeapFreeBytes", "2", MemHeapFreeBytes(2, &free_, &largest));
    number("free", "of heap 2", free_);
    number("largest", "of heap 2", largest);
    ALERTS("MemHeapFreeBytes", "9", MemHeapFreeBytes(9, &free_, &largest));
    ALERTS("MemHeapFreeByOwnerID", "1, 9", freeOwned(1, 9));

    for (i = 2; i <= 0x40; i <<= 1) {
        if (i == 0x10)
            continue;
        probeNumber(args, i);
        ALERTS("MemSetDebugMode", args, setDebug(i));
        ALERTS("MemDebugMode", args, getDebug());
    }
    ALERTS("MemSetDebugMode", "0", setDebug(0));

    for (i = 0; i < sizeof ops; i++) {
        UInt16 j;
        Char *p;

        probeNumber(args, ops[i]);
        MemSet(buffer, sizeof buffer, 0xAA);
        ALERTS("DlkControl", args, dlkControl(ops[i], buffer, buffer + 32));
        changed = 0;
        for (j = 0; j < sizeof buffer; j++)
            if (buffer[j] != 0xAA)
                changed++;
        p = probeNumber(probeResult, changed);
        *p++ = ' ';
        p = probeNumber(p, *(Int32 *)buffer);
        *p++ = ' ';
        probeNumber(p, *(Int32 *)(buffer + 32));
        probe("written", args, probeResult);
    }

    options[0] = 0;
    options[1] = 55;
    options[2] = 0x00400100;
    ALERTS("SndPlaySmf", "a duration", playSmf(0, 2, tune, options, 0, 0, false));
    number("the duration", "", options[1]);
    ALERTS("SndPlaySmf", "command 0", playSmf(0, 0, tune, options, 0, 0, false));
    ALERTS("SndPlaySmf", "command 3", playSmf(0, 3, tune, options, 0, 0, false));
    ALERTS("SndPlaySmf", "a channel", playSmf(tune, 3, tune, options, 0, 0, false));
    tune[9] = 1;
    options[1] = 55;
    ALERTS("SndPlaySmf", "format 1", playSmf(0, 2, tune, options, 0, 0, false));
    number("the duration", "format 1", options[1]);
    tune[11] = 2;
    ALERTS("SndPlaySmf", "format 1, two tracks", playSmf(0, 2, tune, options, 0, 0, false));
    tune[9] = 2;
    ALERTS("SndPlaySmf", "format 2", playSmf(0, 2, tune, options, 0, 0, false));
    tune[9] = 0;
    ALERTS("SndPlaySmf", "format 0, two tracks", playSmf(0, 2, tune, options, 0, 0, false));
    tune[11] = 1;
    tune[12] = 0xE7;
    tune[13] = 40;
    options[1] = 55;
    ALERTS("SndPlaySmf", "by frames", playSmf(0, 2, tune, options, 0, 0, false));
    number("the duration", "by frames", options[1]);
    tune[12] = 0;
    tune[13] = 96;
    tune[0] = 'X';
    ALERTS("SndPlaySmf", "no tune", playSmf(0, 2, tune, options, 0, 0, false));
    tune[0] = 'M';
    tune[14] = 'X';
    ALERTS("SndPlaySmf", "no track", playSmf(0, 2, tune, options, 0, 0, false));

    for (i = 0; i < 18; i++) {
        probeNumber(args, i);
        ALERTS("SysNewOwnerID", args, newOwner());
    }
    DmCreateDatabase(0, "sizes", 'prob', 'data', false);
    id = DmFindDatabase(0, "sizes");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    DmNewRecord(db, &at, 30);
    DmReleaseRecord(db, at, false);
    ALERTS("DmResizeRecord", "to 70000", DmResizeRecord(db, 0, 70000) != 0);
    ALERTS("DmGetLastErr", "", DmGetLastErr());
    ALERTS("DmResizeRecord", "to 0", DmResizeRecord(db, 0, 0) != 0);
    ALERTS("DmGetLastErr", "", DmGetLastErr());
    number("its size", "after", MemHandleSize(DmQueryRecord(db, 0)));
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &number_, 0, 0, 0, 0);
    number("changes", "after", number_);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    DmCreateDatabase(0, "sizes", 'prob', 'data', true);
    id = DmFindDatabase(0, "sizes");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    h = DmNewResource(db, 'aaaa', 1, 30);
    ALERTS("DmResizeResource", "to 70000", DmResizeResource(h, 70000) != 0);
    ALERTS("DmGetLastErr", "", DmGetLastErr());
    number("its size", "after", MemHandleSize(h));
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &number_, 0, 0, 0, 0);
    number("changes", "after", number_);
    ALERTS("MemHandleSetOwner", "a resource's to 3", (MemHandleSetOwner(h, 3), 0));
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);

    alertsClose();
    probeEnd();
    return 0;
}
